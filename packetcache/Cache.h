#ifndef PACKETCACHE_H
#define PACKETCACHE_H

#include "CacheList.h"
#include "CacheHashMap.h"
#include "CachePacket.h"

typedef struct PacketCache {
	CacheList* list;
	CacheHashMap* hashMap;
	size_t capacity;
} PacketCache;

void PacketCache_Init(PacketCache* cache, size_t capacity);
void PacketCache_Clear(PacketCache* cache);

void PacketCache_Get(PacketCache* cache, CachePacket* input, CachePacket* output);
void PacketCache_Set(PacketCache* cache, CachePacket* input);
void PacketCache_Rem(PacketCache* cache, CachePacket* input);

#endif // PACKETCACHE_H