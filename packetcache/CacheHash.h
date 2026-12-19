#ifndef PACKETCACHE_HASH_H
#define PACKETCACHE_HASH_H

#include "CacheList.h"

#include <stdbool.h>

typedef struct CacheBucket {
	struct CacheBucket* next;
	CacheEntry* entry;

	size_t keyLen;
	unsigned char key[PACKETCACHE_MAX_PACKET_SIZE];
} CacheBucket;

typedef struct CacheHashMap {
	CacheList* list;
	size_t bucketCount;
	CacheBucket* buckets;
} CacheHashMap;

void CacheHashMap_Init(CacheHashMap* hash, size_t bucketCount);

CacheEntry* CacheHashMap_Get(CacheHashMap* hash, const size_t keyLen, const unsigned char* key);
void CacheHashMap_Set(CacheHashMap* hash, CacheEntry* entry, const size_t keyLen, const unsigned char* key);
void CacheHashMap_Remove(CacheHashMap* hash, const size_t keyLen, const unsigned char* key);

#endif // PACKETCACHE_HASH_H
