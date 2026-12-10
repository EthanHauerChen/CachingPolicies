#include <cmath>
#include <fstream>
#include <iostream>

#include "cache_policy.h"

CachePolicy::CachePolicy(int c_size, std::string policy_name)
	: csize(c_size),
	  calls(0),
	  hits(0),
	  readHits(0),
	  writeHits(0),
	  evictedDirtyPage(0),
	  policy_name(policy_name)
{
	std::cout << policy_name << " Algorithm is used" << std::endl;
	std::cout << "Cache size is: " << csize << std::endl;
}

CachePolicy::~CachePolicy() = default;

void CachePolicy::referRequest(long long int offset, int size, std::string rwtype)
{
	const int cacheBlockSize = 4 * 1024;
	const int blockCount = static_cast<int>(
		std::ceil(static_cast<double>(size) / cacheBlockSize));

	for (int i = 0; i < blockCount; i++) {
		refer(offset + static_cast<long long int>(i) * cacheBlockSize, rwtype);
	}
}

void CachePolicy::cachehits() const
{
	std::cout << "calls: " << calls << ", hits: " << hits
			  << ", readHits: " << readHits << ", writeHits: " << writeHits
			  << ", evictedDirtyPage: " << evictedDirtyPage << std::endl;

	const float hitRatio = calls == 0 ? 0.0f : static_cast<float>(hits) / calls;
	const float readHitRatio = calls == 0 ? 0.0f : static_cast<float>(readHits) / calls;
	const float writeHitRatio = calls == 0 ? 0.0f : static_cast<float>(writeHits) / calls;

	std::ofstream result("ExperimentalResult.txt", std::ios_base::app);
	if (!result.is_open()) {
		std::cerr << "error: unable to open ExperimentalResult.txt for appending" << std::endl;
		return;
	}

	result << policy_name << " CacheSize " << csize
		   << " calls " << calls << " hits " << hits << " hitRatio " << hitRatio
		   << " readHits " << readHits << " readHitRatio " << readHitRatio
		   << " writeHits " << writeHits << " writeHitRatio " << writeHitRatio
		   << " evictedDirtyPage " << evictedDirtyPage << "\n";
}

void CachePolicy::refresh()
{
	calls = 0;
	hits = 0;
	readHits = 0;
	writeHits = 0;
	evictedDirtyPage = 0;
}
