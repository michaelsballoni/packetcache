/// <summary>
/// A doubly-linked list of cache entries
/// This classes manages data going in and out of the cache
/// </summary>
#pragma once

#include "CachePacket.h"
#include "CacheUtils.h"

typedef struct PacketCacheEntry
{
	struct PacketCacheEntry* prev;
	struct PacketCacheEntry* next;

	time_t expiration;
	time_t lastAccess;

	unsigned short keyLen;
	unsigned short valueLen;

	unsigned char data[PACKETCACHE_MAX_PACKET_SIZE]; // key + value
} PacketCacheEntry;

typedef struct PacketCacheList {
	PacketCacheEntry* head;
	PacketCacheEntry* tail;
	size_t count;
} PacketCacheList;

PacketCacheResult CacheList_Init(PacketCacheList* list);
PacketCacheResult CacheList_Clear(PacketCacheList* list);

PacketCacheResult CacheList_AddEntry
(
	PacketCacheList* list, 
	time_t expiration, 
	unsigned short keyLen,
	const unsigned char* key,
	unsigned short valueLen,
	const unsigned char* value,
	PacketCacheEntry** entry
);
PacketCacheResult CacheList_Promote(PacketCacheList* list, PacketCacheEntry* entry);
PacketCacheResult CacheList_SetValue
(
	PacketCacheList* list, 
	PacketCacheEntry* entry, 
	unsigned short valueLen,
	const unsigned char* value
);
PacketCacheResult CacheList_Rem(PacketCacheList* list, PacketCacheEntry* entry);

PacketCacheResult CacheList_SelfTest(void);
