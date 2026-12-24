/// <summary>
/// A doubly-linked list of cache entries
/// This classes manages data going in and out of the cache
/// </summary>
#ifndef PACKETCACHE_LIST_H
#define PACKETCACHE_LIST_H

#include "CachePacket.h"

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

void CacheList_Init(PacketCacheList* list);
void CacheList_Clear(PacketCacheList* list);

PacketCacheEntry* CacheList_Add(PacketCacheList* list, time_t expiration, size_t dataLen, const unsigned char* data, size_t targetSize);
void CacheList_Promote(PacketCacheList* list, PacketCacheEntry* entry);
const unsigned char* CacheList_GetData(PacketCacheList* list, PacketCacheEntry* entry, size_t* pDataLen);
bool CacheList_Set(PacketCacheList* list, PacketCacheEntry* entry, time_t expiration, size_t dataLen, const unsigned char* data); // returns false if data is too big
void CacheList_Rem(PacketCacheList* list, PacketCacheEntry* entry);

#endif // PACKETCACHE_LIST_H
