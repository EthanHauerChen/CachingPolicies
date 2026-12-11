#ifndef ARC_H
#define ARC_H

#include <list>
#include <string>
#include <unordered_map>

#include "cache_policy.h"

// identifies which resident ARC list contains a cache block
enum class ARCList {
    T1,
    T2
};

// cache block metadata
struct ARCEntry {
    ARCList list;
    // position in T1 or T2 for O(1) updates and eviction
    std::list<long long int>::iterator position;
    bool dirty;
};

class ARCCache : public CachePolicy
{
private:
    // MRU at front, LRU at back
    std::list<long long int> T1;
    std::list<long long int> T2;
    std::list<long long int> B1;
    std::list<long long int> B2;

    // map each resident cache block to its metadata
    std::unordered_map<long long int, ARCEntry> cache;

    // map each ghost entry to its position in the corresponding ghost list
    std::unordered_map<long long int, std::list<long long int>::iterator> ghostB1;
    std::unordered_map<long long int, std::list<long long int>::iterator> ghostB2;

    // target size of T1; target size of T2 is csize - p
    int p;

    // select and evict a cache block
    void replace(long long int key);

    // move a resident block to the MRU position of T2
    void moveToT2(long long int key);

public:
    ARCCache(int cache_size);
    ~ARCCache() = default;

    void refer(long long int key, std::string rwtype) override;
};

#endif