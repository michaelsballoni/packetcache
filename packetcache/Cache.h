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

void PacketCache_Init(PacketCache* cache, size_t capacity);
void PacketCache_Clear(PacketCache* cache);

void PacketCache_Get(PacketCache* cache, PacketCachePacket* input, PacketCachePacket* output);
void PacketCache_Set(PacketCache* cache, PacketCachePacket* input);
void PacketCache_Rem(PacketCache* cache, PacketCachePacket* input);

#endif // PACKETCACHE_H
