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

PacketCacheResult PacketCache_HandleInput(PacketCache* cache, const PacketCachePacket* input, PacketCachePacket* output);

PacketCacheResult PacketCache_SelfTest(void);
