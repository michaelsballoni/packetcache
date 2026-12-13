#ifndef PACKET_CACHE_LIST_H
#define PACKET_CACHE_LIST_H

#include "CacheEntry.h"

typedef struct CacheList {
	CacheEntry* head;
	CacheEntry* tail;
	size_t size;
} CacheList;

void CacheList_Init(CacheList* list);
void CacheList_Destroy(CacheList* list);
void CacheList_Clear(CacheList* list);
void CacheList_Trim(CacheList* list, size_t targetSize);

CacheEntry* CacheList_Add(CacheList* list, time_t expiration, size_t dataLen, unsigned char* data);
unsigned char* CacheList_Get(CacheList* list, CacheEntry* entry, size_t* pDataLen);
void CacheList_Set(CacheList* list, CacheEntry* entry, time_t expiration, size_t dataLen, unsigned char* data);
void CacheList_Remove(CacheList* list, CacheEntry* entry);

#endif // PACKET_CACHE_LIST_H
