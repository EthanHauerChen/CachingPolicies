#ifndef LFU_H
#define LFU_H

#include <list>
#include <string>
#include <unordered_map>

#include "cache_policy.h"

// cache block metadata
struct LFUEntry {
    unsigned long long frequency;
    // position in frequency list for tracking recency, also used for O(1) for eviction/updates
    std::list<long long int>::iterator position;
    bool dirty;
};

class LFUCache : public CachePolicy
{
private:
    // map each cache block to its metadata
    std::unordered_map<long long int, LFUEntry> cache;
    // map each frequency to a list of keys with that frequency
    std::unordered_map<unsigned long long, std::list<long long int>> frequencyList;
    unsigned long long minFrequency; // track current minimum

public:
    LFUCache(int cache_size);
    ~LFUCache() = default;
    
    void refer(long long int key, std::string rwtype) override;
};

#endif