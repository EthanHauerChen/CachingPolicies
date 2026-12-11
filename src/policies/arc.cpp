
#include <algorithm>

#include "policies/arc.h"

ARCCache::ARCCache(int cache_size)
    : CachePolicy(cache_size, "ARC"),
    T1(),
    T2(),
    B1(),
    B2(),
    cache(),
    ghostB1(),
    ghostB2(),
    p(0)
{}

void ARCCache::moveToT2(long long int key) {

    ARCEntry& entry = cache.at(key);

    // move block from T1 to T2
    if (entry.list == ARCList::T1) {

        T1.splice(T2.begin(), T1, entry.position);

        entry.list = ARCList::T2;
        entry.position = T2.begin();
    }

    // move block to MRU position in T2
    else {

        T2.splice(T2.begin(), T2, entry.position);
        entry.position = T2.begin();
    }
}

void ARCCache::replace(long long int key) {

    // determine which list to evict from
    bool evictT1 = !T1.empty() &&
        (T1.size() > static_cast<unsigned long long>(p) ||
        (ghostB2.find(key) != ghostB2.end() &&
         T1.size() == static_cast<unsigned long long>(p)));

    // if the preferred list is empty, use the other list
    if (evictT1 || T2.empty()) {

        // nothing to evict
        if (T1.empty()) {
            return;
        }

        // evict LRU block from T1
        long long int keyToEvict = T1.back();
        T1.pop_back();

        // dirty check
        auto evictedEntry = cache.find(keyToEvict);
        if (evictedEntry != cache.end()) {

            if (evictedEntry->second.dirty) {
                evictedDirtyPage++;
            }

            cache.erase(evictedEntry);
        }

        // move evicted block to MRU position in B1
        auto position = B1.insert(B1.begin(), keyToEvict);
        ghostB1.emplace(keyToEvict, position);
    }

    else {

        // evict LRU block from T2
        long long int keyToEvict = T2.back();
        T2.pop_back();

        // dirty check
        auto evictedEntry = cache.find(keyToEvict);
        if (evictedEntry != cache.end()) {

            if (evictedEntry->second.dirty) {
                evictedDirtyPage++;
            }

            cache.erase(evictedEntry);
        }

        // move evicted block to MRU position in B2
        auto position = B2.insert(B2.begin(), keyToEvict);
        ghostB2.emplace(keyToEvict, position);
    }
}

void ARCCache::refer(long long int key, std::string rwtype) {

    calls++;

    // Case I: cache hit (block is in T1 or T2)
    auto cacheEntry = cache.find(key);

    if (cacheEntry != cache.end()) {

        hits++;

        // move block to T2's MRU position
        moveToT2(key);

        ARCEntry& entry = cache.at(key);

        // record the type of cache hit
        if (rwtype == "Read") {
            readHits++;
        }
        else {
            writeHits++;

            // a write makes the block dirty
            entry.dirty = true;
        }
    }

    // Case II: ghost hit in B1
    else if (ghostB1.find(key) != ghostB1.end()) {

        // increase target size of T1
        int delta = std::max(1, static_cast<int>(B2.size() / B1.size()));
        p = std::min(csize, p + delta);

        // perform replacement before removing key from B1
        replace(key);

        // remove key from B1
        B1.erase(ghostB1.at(key));
        ghostB1.erase(key);

        // insert key into T2's MRU position
        auto position = T2.insert(T2.begin(), key);
        cache.emplace(key, ARCEntry{
            ARCList::T2,
            position,
            rwtype == "Write"
        });
    }

    // Case III: ghost hit in B2
    else if (ghostB2.find(key) != ghostB2.end()) {

        // decrease target size of T1
        int delta = std::max(1, static_cast<int>(B1.size() / B2.size()));
        p = std::max(0, p - delta);

        // perform replacement before removing key from B2
        replace(key);

        // remove key from B2
        B2.erase(ghostB2.at(key));
        ghostB2.erase(key);

        // insert key into T2's MRU position
        auto position = T2.insert(T2.begin(), key);
        cache.emplace(key, ARCEntry{
            ARCList::T2,
            position,
            rwtype == "Write"
        });
    }

    // Case IV: cache miss (completely new block)
    else {

        // Case A: T1 + B1 has reached capacity
        if (T1.size() + B1.size() == static_cast<unsigned long long>(csize)) {

            if (T1.size() < static_cast<unsigned long long>(csize)) {

                // remove LRU block from B1
                long long int keyToRemove = B1.back();
                B1.pop_back();
                ghostB1.erase(keyToRemove);

                replace(key);
            }

            else {

                // T1 contains the entire cache
                // evict LRU block from T1 without adding it to B1
                long long int keyToEvict = T1.back();
                T1.pop_back();

                // dirty check
                auto evictedEntry = cache.find(keyToEvict);
                if (evictedEntry != cache.end()) {

                    if (evictedEntry->second.dirty) {
                        evictedDirtyPage++;
                    }

                    cache.erase(evictedEntry);
                }
            }
        }

        // Case B: T1 + B1 has not reached capacity
        else {

            // check total size of all four lists
            unsigned long long totalSize =
                T1.size() + T2.size() + B1.size() + B2.size();

            if (totalSize >= static_cast<unsigned long long>(csize)) {

                // if total size reaches twice the cache capacity
                if (totalSize == 2ULL * static_cast<unsigned long long>(csize)) {

                    // remove LRU block from B2
                    long long int keyToRemove = B2.back();
                    B2.pop_back();
                    ghostB2.erase(keyToRemove);
                }

                replace(key);
            }
        }

        // insert new block into T1's MRU position
        auto position = T1.insert(T1.begin(), key);
        cache.emplace(key, ARCEntry{
            ARCList::T1,
            position,
            rwtype == "Write"
        });
    }
}
