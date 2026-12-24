#ifndef PACKETCACHE_H
#define PACKETCACHE_H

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

PacketCacheResult PacketCache_Get(PacketCache* cache, PacketCachePacket* input, PacketCachePacket* output);
PacketCacheResult PacketCache_Set(PacketCache* cache, PacketCachePacket* input);
PacketCacheResult PacketCache_Rem(PacketCache* cache, PacketCachePacket* input);

#endif // PACKETCACHE_H
