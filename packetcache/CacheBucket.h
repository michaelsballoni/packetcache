#pragma once

#include "CacheList.h"

typedef struct PacketCacheBucket {
	struct PacketCacheBucket* next;
	PacketCacheEntry* entry;

	size_t keyLen;
	unsigned char key[PACKETCACHE_MAX_PACKET_SIZE];
} PacketCacheBucket;

PacketCacheResult CacheBucket_Get
(
	PacketCacheBucket* bucket,
	const size_t keyLen,
	const unsigned char* key,
	PacketCacheEntry** pEntry
);

PacketCacheResult CacheBucket_Set
(
	PacketCacheBucket** bucket,
	PacketCacheEntry* entry,
	const size_t keyLen,
	const unsigned char* key
);

PacketCacheResult CacheBucket_Remove
(
	PacketCacheBucket** bucket,
	const size_t keyLen,
	const unsigned char* key
);

PacketCacheResult CacheBucket_SelfTest(void);

inline void CacheBucket_Dump(const char* area, PacketCacheBucket* bucket) {
#ifdef _DEBUG
	printf("%s: (%p):", area, (void*)bucket);
	if (bucket == NULL) {
		printf(" (NULL)");
	}
	else {
		while (bucket != NULL) {
			printf(" [%s]", bucket->key);
			bucket = bucket->next;
		}
	}
	printf("\n");
#else
	(void)area;
	(void)bucket;
#endif
}
