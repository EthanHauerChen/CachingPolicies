#ifndef ARC_H
#define ARC_H

#include <list>
#include <string>
#include <unordered_map>

#include "cache_policy.h"

// identifies which ARC list a block belongs to
enum class ARCList {
    T1, // recently referenced blocks currently in cache
    T2, // frequently referenced blocks currently in cache
    B1, // ghost entries evicted from T1
    B2  // ghost entries evicted from T2
};

// metadata for each tracked block
struct ARCEntry {
    ARCList list;

    // position in the corresponding ARC list, for O(1) access and delete
    std::list<long long int>::iterator position;

    bool dirty;
};

class ARCCache : public CachePolicy
{
private:
    // front = MRU, back = LRU
    std::list<long long int> T1;

    // front = MFU, back = LFU
    std::list<long long int> T2;

    // front = MR evicted, back = LR evicted
    std::list<long long int> B1;

    // front = MR evicted, back = LR evicted
    std::list<long long int> B2;

    // tracks all blocks in T1, T2, B1, and B2
    std::unordered_map<long long int, ARCEntry> entries;

    // adaptive target size for T1, based on hits in B1 and B2
    int p;

    // return the list corresponding to the specified ARC list
    std::list<long long int>& listFor(ARCList list);

    // move a block to the front of another ARC list and update its metadata
    void moveToFront(long long int key, ARCList destination);

    // perform replacement operation, selects a victim from T1 or T2 and moves it to B1 or B2
    void replace(long long int key);

    // remove block from its current list and the entries map
    void eraseEntry(long long int key);

    // enforce ghost-list capacity limits
    void trimGhostLists();

public:
    explicit ARCCache(int cache_size);
    ~ARCCache() = default;

    void refer(long long int key, std::string rwtype) override;
};

#endif // ARC_H