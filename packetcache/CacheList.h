/// <summary>
/// A doubly-linked list of cache entries
/// This classes manages data going in and out of the cache
/// </summary>
#ifndef PACKETCACHE_LIST_H
#define PACKETCACHE_LIST_H

#include "CachePacket.h"

typedef struct CacheEntry
{
	struct CacheEntry* prev;
	struct CacheEntry* next;

	time_t expiration;
	time_t lastAccess;

	size_t dataLen;
	unsigned char data[PACKETCACHE_MAX_PACKET_SIZE];
} CacheEntry;

typedef struct CacheList {
	CacheEntry* head;
	CacheEntry* tail;
	size_t size;
} CacheList;

void CacheList_Init(CacheList* list);
void CacheList_Destroy(CacheList* list);
void CacheList_Clear(CacheList* list);
void CacheList_Trim(CacheList* list, size_t targetSize);

CacheEntry* CacheList_Add(CacheList* list, time_t expiration, size_t dataLen, const unsigned char* data);
const unsigned char* CacheList_Get(CacheList* list, CacheEntry* entry, size_t* pDataLen);
void CacheList_Set(CacheList* list, CacheEntry* entry, time_t expiration, size_t dataLen, const unsigned char* data);
void CacheList_Remove(CacheList* list, CacheEntry* entry);

#endif // PACKETCACHE_LIST_H
