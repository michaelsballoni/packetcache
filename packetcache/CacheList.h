/// <summary>
/// A doubly-linked list of cache entries
/// This classes manages data going in and out of the cache
/// </summary>
#ifndef PACKETCACHE_LIST_H
#define PACKETCACHE_LIST_H

#include <time.h>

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
	size_t count;
} CacheList;

void CacheList_Init(CacheList* list);
void CacheList_Clear(CacheList* list);

CacheEntry* CacheList_Add(CacheList* list, time_t expiration, size_t dataLen, const unsigned char* data, size_t targetSize);
void CacheList_Promote(CacheList* list, CacheEntry* entry);
const unsigned char* CacheList_GetData(CacheList* list, CacheEntry* entry, size_t* pDataLen);
bool CacheList_Set(CacheList* list, CacheEntry* entry, time_t expiration, size_t dataLen, const unsigned char* data); // returns false if data is too big
void CacheList_Rem(CacheList* list, CacheEntry* entry);

#endif // PACKETCACHE_LIST_H
