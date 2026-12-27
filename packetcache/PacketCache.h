#pragma once

#include "CacheList.h"
#include "CacheHashMap.h"
#include "CachePacket.h"

typedef struct PacketCache {
	PacketCacheList* list;
	PacketCacheHashMap* hashMap;
	size_t capacity;
} PacketCache;

PacketCacheResult PacketCache_Init(PacketCache* cache, size_t capacity);
PacketCacheResult PacketCache_Clear(PacketCache* cache);

PacketCacheResult PacketCache_Get(PacketCache* cache, const PacketCachePacket* input, PacketCachePacket* output);
PacketCacheResult PacketCache_Set(PacketCache* cache, const PacketCachePacket* input);
PacketCacheResult PacketCache_Rem(PacketCache* cache, const PacketCachePacket* input);

PacketCacheResult PacketCache_SelfTest(void);
