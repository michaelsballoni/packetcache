/// <summary>
/// A doubly-linked list of cache entries
/// This classes manages data going in and out of the cache
/// </summary>
#ifndef PACKETCACHE_LIST_H
#define PACKETCACHE_LIST_H

#include "CachePacket.h"

typedef enum PacketCacheResult {
	PCR_Success,
	PCR_NotFound,
	PCR_MallocFail,
	PCR_DataTooBig,
} PacketCacheResult;

#define PCR_MALLOC(T) T* obj = (T*)malloc(sizeof(T)); { if (obj == NULL) return PCR_MallocFail; }

typedef struct PacketCacheEntry
{
	struct PacketCacheEntry* prev;
	struct PacketCacheEntry* next;

	time_t expiration;
	time_t lastAccess;

	size_t dataLen;
	unsigned char data[PACKETCACHE_MAX_PACKET_SIZE];
} PacketCacheEntry;

typedef struct PacketCacheList {
	PacketCacheEntry* head;
	PacketCacheEntry* tail;
	size_t count;
} PacketCacheList;

PacketCacheResult CacheList_Init(PacketCacheList* list);
PacketCacheResult CacheList_Clear(PacketCacheList* list);

PacketCacheResult CacheList_Add(PacketCacheList* list, time_t expiration, size_t dataLen, const unsigned char* data, PacketCacheEntry** entry, size_t targetSize);
PacketCacheResult CacheList_Promote(PacketCacheList* list, PacketCacheEntry* entry);
PacketCacheResult CacheList_GetData(PacketCacheList* list, PacketCacheEntry* entry, size_t* pDataLen, const unsigned char** pData);
PacketCacheResult CacheList_Set(PacketCacheList* list, PacketCacheEntry* entry, time_t expiration, size_t dataLen, const unsigned char* data); // returns false if data is too big
PacketCacheResult CacheList_Rem(PacketCacheList* list, PacketCacheEntry* entry);

#endif // PACKETCACHE_LIST_H
