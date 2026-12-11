#ifndef LIRS_H
#define LIRS_H

#include <list>
#include <string>
#include <unordered_map>

#include "cache_policy.h"

// a block is either in the LIR or HIR
enum class LIRSStatus {
    LIR,
    HIR
};

// metadata for each block
struct LIRSEntry {
    LIRSStatus status;
    bool inCache;
    bool dirty;

    bool inStack; // remembers evicted HIR blocks
    bool inQueue;

    // valid only when the corresponding membership flag is true.f
    std::list<long long int>::iterator stackPosition;
    std::list<long long int>::iterator queuePosition;

    LIRSEntry()
        : status(LIRSStatus::HIR),
          inCache(false),
          dirty(false),
          inStack(false),
          inQueue(false) {}
};

class LIRSCache : public CachePolicy
{
private:
    // top = most recently referenced
    // bottom  = least recently referenced
    std::list<long long int> stackS;

    // front = least recently referenced in-cache HIR block (next victim)
    // back  = most recently referenced in-cache HIR block
    // contains every in-cache HIR block, ordering used for eviction policy
    std::list<long long int> queueQ;

    // tracks in-cache blocks plus evicted HIR history entries retained in stackS
    std::unordered_map<long long int, LIRSEntry> entries;

    // constructor should reserve %1 of cache for HIR, with a minimum of 1 slot (cache size >= 2)
    int lirCapacity;
    int hirCapacity;
    int lirCount;

    // move an existing block to the MRU end of the relevant structure
    void moveToTopOfS(long long int key);
    void moveToBackOfQ(long long int key);

    // remove HIR entries from the bottom of S until its bottom is an LIR
    // evicted HIR entries removed from S are also removed from entries
    void pruneStack();

    // promote an in-cache HIR block to LIR and demote the bottom LIR block
    // caller moves the promoted block to the top of S first
    void promoteToLIR(long long int key);

    // evict the least-recently referenced evicted HIR block (the front of Q)
    // keep metadata only if it remains in S
    void evictHIR();

public:
    explicit LIRSCache(int cache_size);
    ~LIRSCache() = default;

    void refer(long long int key, std::string rwtype) override;
};

#endif // LIRS_H
