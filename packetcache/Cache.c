#include "pch.h"
#include "Cache.h"

void PacketCache_Init(PacketCache* cache, size_t capacity) {
	cache->capacity = capacity;

	cache->list = (PacketCacheList*)malloc(sizeof(PacketCacheList));
	CacheList_Init(cache->list);

	cache->hashMap = (PacketCacheHashMap*)malloc(sizeof(PacketCacheHashMap));
	CacheHashMap_Init(cache->hashMap, capacity);
}

void PacketCache_Clear(PacketCache* cache) {
	CacheList_Clear(cache->list);
}

void PacketCache_Get(PacketCache* cache, PacketCachePacket* input, PacketCachePacket* output) {
	PacketCacheEntry* entry = CacheHashMap_Get(cache->hashMap, input->keyLen, input->key);
	if (!entry) {
		output->op = PCOP_Failure;
		return;
	}

	output->op = PCOP_Success;
	output->valueLen = entry->dataLen;
	memcpy(output->value, entry->data, output->valueLen);

	CacheList_Promote(cache->list, entry);
}

void PacketCache_Set(PacketCache* cache, PacketCachePacket* input) {
	PacketCacheEntry* entry = CacheHashMap_Get(cache->hashMap, input->keyLen, input->key);
	if (entry) {
		memset(entry->data, 0, entry->dataLen); // clean slate
		entry->dataLen = entry->dataLen;
		memcpy(entry->data, input->value, entry->dataLen);
		CacheList_Promote(cache->list, entry);
	}
	else {
		entry = CacheList_Add(cache->list, input->expiration, input->valueLen, input->value, cache->capacity);
		CacheHashMap_Set(cache->hashMap, entry, input->keyLen, input->key);
	}
}

void PacketCache_Rem(PacketCache* cache, PacketCachePacket* input) {
	PacketCacheEntry* entry = CacheHashMap_Get(cache->hashMap, input->keyLen, input->key);
	if (!entry)
		return;

	CacheHashMap_Rem(cache->hashMap, input->keyLen, input->key);
	CacheList_Rem(cache->list, entry);
}
