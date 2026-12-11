#include <stdexcept>

#include "policies/lirs.h"

LIRSCache::LIRSCache(int cache_size)
    : CachePolicy(cache_size, "LIRS"),
      stackS(),
      queueQ(),
      entries(),
      lirCapacity(0),
      hirCapacity(0),
      lirCount(0)
{
    if (cache_size < 2) {
        throw std::invalid_argument("LIRS cache size must be at least 2");
    }

    // reserve 1% of cache for HIR, minimum 1
    hirCapacity = cache_size / 100;
    if (hirCapacity < 1) {
        hirCapacity = 1;
    }

    lirCapacity = cache_size - hirCapacity;
}

// move a block to the most-recently-referenced position in stack
void LIRSCache::moveToTopOfS(long long int key)
{
    auto entryIt = entries.find(key);
    if (entryIt == entries.end()) {
        return;
    }

    LIRSEntry& entry = entryIt->second;

    if (entry.inStack) {
        stackS.erase(entry.stackPosition);
    }

    stackS.push_front(key);
    entry.stackPosition = stackS.begin();
    entry.inStack = true;
}

// move an in-cache HIR block to the most-recently-referenced position in Q
void LIRSCache::moveToBackOfQ(long long int key)
{
    auto entryIt = entries.find(key);
    if (entryIt == entries.end()) {
        return;
    }

    LIRSEntry& entry = entryIt->second;

    if (entry.inQueue) {
        queueQ.erase(entry.queuePosition);
    }

    queueQ.push_back(key);
    entry.queuePosition = --queueQ.end();
    entry.inQueue = true;
}

// remove HIR blocks from bottom of stack until reach an LIR block
// in-cache HIR block stays in Q even if removed from stack
// safe to discard evicted HIR block once removed from stack
void LIRSCache::pruneStack()
{
    while (!stackS.empty()) {
        long long int key = stackS.back();
        auto entryIt = entries.find(key);

        LIRSEntry& entry = entryIt->second;

        if (entry.status == LIRSStatus::LIR) {
            break;
        }

        stackS.pop_back();
        entry.inStack = false;

        if (!entry.inCache) {
            entries.erase(entryIt);
        }
    }
}

// promote an in-cache HIR block to LIR and demote the bottom LIR block to HIR.
void LIRSCache::promoteToLIR(long long int key)
{
    auto promotedIt = entries.find(key);
    if (promotedIt == entries.end()) {
        throw std::logic_error("LIRS: cannot promote an untracked block");
    }

    LIRSEntry& promotedEntry = promotedIt->second;

    // The bottom of S must be an LIR block. Validate it before modifying
    // either block so an invariant failure does not leave partial state.
    if (stackS.empty() || stackS.back() == key) {
        throw std::logic_error("LIRS: no LIR block available for demotion");
    }

    long long int demotedKey = stackS.back();
    auto demotedIt = entries.find(demotedKey);

    if (demotedIt == entries.end() ||
        demotedIt->second.status != LIRSStatus::LIR ||
        !demotedIt->second.inCache) {
        throw std::logic_error("LIRS: bottom of stack S is not a inCache LIR block");
    }

    // promoted block may be either:
    // - in-cache HIR block already in Q or
    // - a evicted HIR history entry that has just been loaded.
    if (promotedEntry.inQueue) {
        queueQ.erase(promotedEntry.queuePosition);
        promotedEntry.inQueue = false;
    }

    promotedEntry.status = LIRSStatus::LIR;
    ++lirCount;

    demotedIt->second.status = LIRSStatus::HIR;
    --lirCount;

    // demoted block becomes an in-cache HIR block at the MRU end of Q.
    moveToBackOfQ(demotedKey);
}

// evict the least-recently-referenced in-cache HIR block (front of Q).
void LIRSCache::evictHIR()
{
    if (queueQ.empty()) {
        throw std::logic_error("LIRS: no inCache HIR block available for eviction");
    }

    long long int keyToEvict = queueQ.front();
    auto entryIt = entries.find(keyToEvict);

    if (entryIt == entries.end() || !entryIt->second.inCache ||
        entryIt->second.status != LIRSStatus::HIR ||
        !entryIt->second.inQueue) {
        throw std::logic_error("LIRS: invalid HIR eviction candidate");
    }

    LIRSEntry& entry = entryIt->second;

    queueQ.pop_front();
    entry.inQueue = false;
    entry.inCache = false;

    if (entry.dirty) {
        evictedDirtyPage++;
    }

    if (!entry.inStack) {
        entries.erase(entryIt);
    }
}

void LIRSCache::refer(long long int key, std::string rwtype)
{
    calls++;

    auto entryIt = entries.find(key);

    // cache hit
    if (entryIt != entries.end() && entryIt->second.inCache) {
        hits++;

        LIRSEntry& entry = entryIt->second;

        if (rwtype == "Read") {
            readHits++;
        }
        else {
            writeHits++;
            entry.dirty = true;
        }

        // in-cache LIR block is referenced.
        if (entry.status == LIRSStatus::LIR) {
            bool wasBottomOfS = (!stackS.empty() && stackS.back() == key);

            moveToTopOfS(key);

            // moving the bottom LIR block can expose HIR blocks at the bottom of stack, so prune when this happens.
            if (wasBottomOfS) {
                pruneStack();
            }

            return;
        }

        // in-cache HIR block is referenced
        bool wasInStack = entry.inStack;
        moveToTopOfS(key);

        if (wasInStack) {
            // HIR block already in stack is promoted to LIR.
            promoteToLIR(key);
            pruneStack();
        }
        else {
            // HIR block that was not in stack remains HIR, recency updated in Q, add to the top of S.
            moveToBackOfQ(key);
        }

        return;
    }

    // cache miss
    bool wasInStack = (entryIt != entries.end() && entryIt->second.inStack);

    // cache occupancy is number of LIR blocks + in-cache HIR blocks
    // Q contains every in-cache HIR block; can also contain ghosts
    int inCacheCount = lirCount + static_cast<int>(queueQ.size());
    if (inCacheCount >= csize) {
        evictHIR();
    }

    // re-find the entry after eviction. if the key is a retained HIR history entry, preserve its stack position. otherwise create fresh metadata
    entryIt = entries.find(key);

    if (entryIt == entries.end()) {
        LIRSEntry newEntry;
        newEntry.inCache = true;
        newEntry.dirty = (rwtype == "Write");
        entryIt = entries.emplace(key, newEntry).first;
    }
    else {
        if (entryIt->second.status == LIRSStatus::LIR) {
            throw std::logic_error("LIRS: a noninCache block cannot have LIR status");
        }

        entryIt->second.inCache = true;
        entryIt->second.dirty = (rwtype == "Write");
    }

    // fill the LIR set while it has not reached its capacity.
    if (lirCount < lirCapacity) {
        entryIt->second.status = LIRSStatus::LIR;
        ++lirCount;
        moveToTopOfS(key);
        return;
    }

    // LIR set is full, so a new block initially enters as HIR.
    entryIt->second.status = LIRSStatus::HIR;
    moveToTopOfS(key);

    if (wasInStack) {
        // re-reference to a evicted HIR block still remembered in stack. promote to LIR and demote the bottom LIR block
        promoteToLIR(key);
        pruneStack();
    }
    else {
        // first-time (or no-longer-remembered) reference remains HIR.
        moveToBackOfQ(key);
    }
}
