#ifndef PACKETCACHE_HASH_H
#define PACKETCACHE_HASH_H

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

void CacheHashMap_Init(PacketCacheHashMap* hash, size_t capacity);
void CacheHashMap_Clear(PacketCacheHashMap* hash);

PacketCacheEntry* CacheHashMap_Get(PacketCacheHashMap* hash, const size_t keyLen, const unsigned char* key);
void CacheHashMap_Set(PacketCacheHashMap* hash, PacketCacheEntry* entry, const size_t keyLen, const unsigned char* key);
void CacheHashMap_Rem(PacketCacheHashMap* hash, const size_t keyLen, const unsigned char* key);

#endif // PACKETCACHE_HASH_H
