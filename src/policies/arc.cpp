#include <algorithm>
#include <stdexcept>

#include "policies/arc.h"

ARCCache::ARCCache(int cache_size)
    : CachePolicy(cache_size, "ARC"),
      T1(),
      T2(),
      B1(),
      B2(),
      entries(),
      p(0)
{
    if (cache_size < 1) {
        throw std::invalid_argument("ARC cache size must be at least 1");
    }
}

// return the list corresponding to the specified ARC list
std::list<long long int>& ARCCache::listFor(ARCList list)
{
    switch (list) {
        case ARCList::T1:
            return T1;

        case ARCList::T2:
            return T2;

        case ARCList::B1:
            return B1;

        case ARCList::B2:
            return B2;
    }

    throw std::logic_error("ARC: invalid list identifier");
}

// move a block to the front of another ARC list
void ARCCache::moveToFront(long long int key, ARCList destination)
{
    auto entryIt = entries.find(key);

    if (entryIt == entries.end()) {
        return;
    }

    ARCEntry& entry = entryIt->second;

    // remove the block from its current list
    std::list<long long int>& oldList = listFor(entry.list);
    oldList.erase(entry.position);

    // insert the block at the front of the destination list
    std::list<long long int>& newList = listFor(destination);
    newList.push_front(key);

    // update block metadata
    entry.list = destination;
    entry.position = newList.begin();
}

// remove a block from its current list and the entries map
void ARCCache::eraseEntry(long long int key)
{
    auto entryIt = entries.find(key);

    if (entryIt == entries.end()) {
        return;
    }

    ARCEntry& entry = entryIt->second;

    // remove from the corresponding ARC list
    std::list<long long int>& currentList = listFor(entry.list);
    currentList.erase(entry.position);

    // remove from the entries map
    entries.erase(entryIt);
}

// perform replacement operation
void ARCCache::replace(long long int key)
{
    // check if block is in B2
    auto requestIt = entries.find(key);

    bool inB2 = (requestIt != entries.end() &&
                 requestIt->second.list == ARCList::B2);

    // check which resident list should provide the victim
    bool replaceT1 = !T1.empty() &&
                     ((inB2 && static_cast<int>(T1.size()) == p) ||
                      static_cast<int>(T1.size()) > p);

    // use T1 if T2 is empty
    if (!replaceT1 && T2.empty()) {
        replaceT1 = true;
    }

    // replacement from T1
    if (replaceT1) {

        if (T1.empty()) {
            throw std::logic_error("ARC: no available replacement candidate");
        }

        // select LRU block in T1
        long long int keyToEvict = T1.back();

        auto evictedEntry = entries.find(keyToEvict);

        if (evictedEntry != entries.end()) {

            // dirty check
            if (evictedEntry->second.dirty) {
                evictedDirtyPage++;
            }

            evictedEntry->second.dirty = false;
        }

        // move the evicted block from T1 to B1
        moveToFront(keyToEvict, ARCList::B1);
    }

    // replacement from T2
    else {

        if (T2.empty()) {
            throw std::logic_error("ARC: no available replacement candidate");
        }

        // select LRU block in T2
        long long int keyToEvict = T2.back();

        auto evictedEntry = entries.find(keyToEvict);

        if (evictedEntry != entries.end()) {

            // dirty check
            if (evictedEntry->second.dirty) {
                evictedDirtyPage++;
            }

            evictedEntry->second.dirty = false;
        }

        // move the evicted block from T2 to B2
        moveToFront(keyToEvict, ARCList::B2);
    }
}

// enforce ghost-list capacity
void ARCCache::trimGhostLists()
{
    const std::size_t capacity = static_cast<std::size_t>(csize);
    const std::size_t maxEntries = 2 * capacity;

    // B1 cannot exceed the cache capacity
    while (B1.size() > capacity) {
        eraseEntry(B1.back());
    }

    // B2 cannot exceed the cache capacity
    while (B2.size() > capacity) {
        eraseEntry(B2.back());
    }

    // total number of tracked entries cannot exceed 2c
    while (entries.size() > maxEntries) {

        // remove LRU B2 ghost entry
        if (!B2.empty()) {
            eraseEntry(B2.back());
        }

        // use B1 if B2 is empty
        else if (!B1.empty()) {
            eraseEntry(B1.back());
        }

        else {
            break;
        }
    }
}

void ARCCache::refer(long long int key, std::string rwtype)
{
    calls++;

    auto entryIt = entries.find(key);

    // cache hit
    if (entryIt != entries.end() &&
        (entryIt->second.list == ARCList::T1 ||
         entryIt->second.list == ARCList::T2)) {

        hits++;

        ARCEntry& entry = entryIt->second;

        if (rwtype == "Read") {
            readHits++;
        }
        else {
            writeHits++;
            entry.dirty = true;
        }

        moveToFront(key, ARCList::T2);
        trimGhostLists();

        return;
    }

    // ghost hit -T1
    if (entryIt != entries.end() &&
        entryIt->second.list == ARCList::B1) {

        // increase the target size of T1
        std::size_t delta = std::max<std::size_t>(
            1, B2.size() / B1.size());

        p = std::min(csize, p + static_cast<int>(delta));

        replace(key);
        moveToFront(key, ARCList::T2);
        entries.find(key)->second.dirty = (rwtype == "Write");
        trimGhostLists();

        return;
    }

    // ghost hit - T2
    if (entryIt != entries.end() &&
        entryIt->second.list == ARCList::B2) {

        // decrease the target size of T1
        std::size_t delta = std::max<std::size_t>(
            1, B1.size() / B2.size());

        p = std::max(0, p - static_cast<int>(delta));

        replace(key);
        moveToFront(key, ARCList::T2);
        entries.find(key)->second.dirty = (rwtype == "Write");
        trimGhostLists();

        return;
    }

    // cache miss
    const std::size_t t1B1Size = T1.size() + B1.size();

    // T1 + B1 has reached the cache capacity
    if (t1B1Size == static_cast<std::size_t>(csize)) {
        if (T1.size() < static_cast<std::size_t>(csize)) {

            eraseEntry(B1.back());
            replace(key);
        }
        // T1 occupies the entire cache
        else {

            // evict the LRU block in T1, without retaining its ghost entry
            long long int keyToEvict = T1.back();

            auto evictedEntry = entries.find(keyToEvict);

            if (evictedEntry != entries.end()) {
                // dirty check
                if (evictedEntry->second.dirty) {
                    evictedDirtyPage++;
                }
            }

            eraseEntry(keyToEvict);
        }
    }

    // T1 + B1 has room for another entry
    else if (t1B1Size < static_cast<std::size_t>(csize)) {

        const std::size_t totalSize =
            T1.size() + T2.size() + B1.size() + B2.size();

        // if total directory size has reached cache capacity
        if (totalSize >= static_cast<std::size_t>(csize)) {

            if (totalSize == 2 * static_cast<std::size_t>(csize)) {

                // remove the LRU ghost entry from B2
                if (!B2.empty()) {
                    eraseEntry(B2.back());
                }
                else if (!B1.empty()) {
                    eraseEntry(B1.back());
                }
            }

            replace(key);
        }
    }
    
    T1.push_front(key);

    // insert metadata
    entries.emplace(
        key,
        ARCEntry{
            ARCList::T1,
            T1.begin(),
            rwtype == "Write"
        }
    );

    trimGhostLists();
}