#include "policies/lfu.h"

LFUCache::LFUCache(int cache_size)
    : CachePolicy(cache_size, "LFU"),
    cache(),
    frequencyList(),
    minFrequency(0)
{}

void LFUCache::refer(long long int key, std::string rwtype) {
    calls++;

    // cache miss
    if (cache.find(key) == cache.end()) {

        // if cache is full
        if (cache.size() >= static_cast<unsigned long long>(csize)) {

            // find LFU entry, pick LRU if there is a tie
            std::list<long long int>& minList = frequencyList.at(minFrequency);
            long long int keyToEvict = minList.back();

            // evict from frequency list
            minList.pop_back();

            // evict from cache
            auto evictedEntry = cache.find(keyToEvict);
            if (evictedEntry != cache.end()) {
                // dirty check
                if (evictedEntry->second.dirty) {
                    evictedDirtyPage++;
                }

                // evict from cache
                cache.erase(evictedEntry);
            }

            if (minList.empty()) {
                frequencyList.erase(minFrequency);
            }
        }

        // insert cache entry
        auto position = frequencyList[1].insert(frequencyList[1].begin(), key);
        cache.emplace(key, LFUEntry{1, position, rwtype == "Write"});

        // newly inserted page has frequency 1
        minFrequency = 1;
    }

    // cache hit
    else {
        hits++;

        LFUEntry& entry = cache.find(key)->second;
        unsigned long long oldFrequency = entry.frequency;

        // remove from old frequency list
        std::list<long long int>& oldList = frequencyList.at(oldFrequency);
        oldList.erase(entry.position);

        // if frequency list empty
        if (oldList.empty()) {

            frequencyList.erase(oldFrequency);

            if (minFrequency == oldFrequency) {
                minFrequency++;
            }
        }

        // update cache entry's frequency
        entry.frequency++;

        // update frequency list
        std::list<long long int>& newList = frequencyList[entry.frequency];
        entry.position = newList.insert(newList.begin(), key);

        // Record the type of cache hit.
        if (rwtype == "Read") {
            readHits++;
        }
        else {
            writeHits++;

            // A write makes the page dirty.
            // A subsequent read must not make it clean again.
            entry.dirty = true;
        }
    }
}