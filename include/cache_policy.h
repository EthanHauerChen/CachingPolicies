#ifndef CACHE_POLICY_H
#define CACHE_POLICY_H

#include <string>
#include <unordered_map>

class CachePolicy
{
protected:
	int csize;
	std::unordered_map<long long int, std::string> accessType;

	long long int calls;
	long long int hits;
	long long int readHits;
	long long int writeHits;
	long long int evictedDirtyPage;

public:
	CachePolicy(int capacity, std::string policy_name);
	virtual ~CachePolicy() = default;

    // handle memory reference (count cache hit/miss, eviction policy, etc)
	virtual void refer(long long int key, std::string rwtype) = 0;
    // access all cache blocks (4K cache blocks) that the memory request covers 
	void referRequest(long long int offset, int size, std::string rwtype);

	void cachehits() const;
	void refresh();

private:
	std::string policy_name;
};

#endif
