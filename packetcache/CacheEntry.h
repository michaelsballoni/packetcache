#ifndef PACKET_CACHE_ENTRY_H
#define PACKET_CACHE_ENTRY_H

#include <stdlib.h>
#include <time.h>

typedef struct CacheEntry
{
	struct CacheEntry* prev;
	struct CacheEntry* next;

	time_t expiration;
	time_t lastAccess;

	size_t dataLen;
	unsigned char* data;
} CacheEntry;

inline void CacheEntry_Init(CacheEntry* entry, time_t expiration, size_t dataLen, unsigned char* data) {
	*entry = (CacheEntry){ .lastAccess = time(NULL), .expiration = expiration, .dataLen = dataLen, .data = data };
}

inline void CacheEntry_Destroy(CacheEntry* entry) {
	free(entry->data);
	*entry = (CacheEntry){ 0 };
}

inline size_t CacheEntry_GetSize(CacheEntry* entry) {
	return
		2 * sizeof(time_t) +
		3 * sizeof(CacheEntry*) + // self, prev, next
		entry->dataLen + sizeof(size_t);
}

#endif // PACKET_CACHE_ENTRY_H
