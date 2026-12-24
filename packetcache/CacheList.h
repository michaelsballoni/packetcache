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
	PCR_AssertionFailure,
} PacketCacheResult;

#define PCR_MALLOC(T) \
	T* obj = (T*)malloc(sizeof(T)); \
	{ if (obj == NULL) return PCR_MallocFail; }

#define PCR_ASSERT(val, desired) \
	{ \
		PacketCacheResult result = (val); \
		if (result != desired) { \
			printf("Assertion Failure: %d is not %d; %s line %d\n", (int)result, (int)desired, __FILE__, __LINE__); \
			return PCR_AssertionFailure; \
		} \
	}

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
); // returns false if value is too big
PacketCacheResult CacheList_Rem(PacketCacheList* list, PacketCacheEntry* entry);

// FORNOW
//PacketCacheResult CacheList_SelfTest();

#endif // PACKETCACHE_LIST_H
