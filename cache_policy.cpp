#include <list>
#include <unordered_map>
#include <iostream>
#include <fstream>
#include <ctime>
#include "cache_policy.h"
#include <string.h>
using namespace std; 

CachePolicy::CachePolicy(int n, string policy_name) {
	csize = n;
	hits = 0;	// "hits" records the number of cache hit
	total_hits = 0;
	calls = 0;	// "calls" records the the number of total calls 
	total_calls = 0;
	migration = 0;	// "migration" records the number of data that is not cached in the optane while calling and need to be migrated into Optane then
	total_migration = 0;

	readHits = 0; 
	writeHits = 0; 
	evictedDirtyPage = 0; 
	
	std::cout << policy_name << " Algorithm is used" << std::endl;
	std::cout << "Cache size is: " << csize <<  std::endl;
}

CachePolicy::~CachePolicy() {
	csize = 0;
	hits = 0;	// "hits" records the number of cache hit
	total_hits = 0;
	calls = 0;	// "calls" records the the number of total calls 
	total_calls = 0;
	migration = 0;	// "migration" records the number of data that is not cached in the optane while calling and need to be migrated into Optane then
	total_migration = 0;

	readHits = 0; 
	writeHits = 0; 
	evictedDirtyPage = 0; 
	accessType.clear();
}