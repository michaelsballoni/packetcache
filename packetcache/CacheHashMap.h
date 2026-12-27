#pragma once

#include "CacheList.h"

typedef struct PacketCacheBucket {
	struct PacketCacheBucket* next;
	PacketCacheEntry* entry;

	size_t keyLen;
	unsigned char key[PACKETCACHE_MAX_PACKET_SIZE];
} PacketCacheBucket;

typedef struct PacketCacheHashMap {
	size_t bucketCount;
	PacketCacheBucket* buckets;
} PacketCacheHashMap;

PacketCacheResult CacheHashMap_Init(PacketCacheHashMap* hash, size_t capacity);
PacketCacheResult CacheHashMap_Clear(PacketCacheHashMap* hash);

PacketCacheResult CacheHashMap_Get
(
	PacketCacheHashMap* hash, 
	const size_t keyLen, 
	const unsigned char* key, 
	PacketCacheEntry** pEntry
);
PacketCacheResult CacheHashMap_Set
(
	PacketCacheHashMap* hash, 
	PacketCacheEntry* entry, 
	const size_t keyLen, 
	const unsigned char* key
);
PacketCacheResult CacheHashMap_Rem
(
	PacketCacheHashMap* hash, 
	const size_t keyLen, 
	const unsigned char* key
);

PacketCacheResult CacheHashMap_SelfTest(void);