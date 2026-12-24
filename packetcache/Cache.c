#include "pch.h"
#include "Cache.h"

PacketCacheResult PacketCache_Init(PacketCache* cache, size_t capacity) {
	cache->capacity = capacity;
	cache->list = (PacketCacheList*)malloc(sizeof(PacketCacheList));
	PacketCacheResult result = CacheList_Init(cache->list);
	if (result != PCR_Success)
		return result;

	cache->hashMap = (PacketCacheHashMap*)malloc(sizeof(PacketCacheHashMap));
	result = CacheHashMap_Init(cache->hashMap, capacity);
	if (result != PCR_Success)
		return result;

	return PCR_Success;
}

PacketCacheResult PacketCache_Clear(PacketCache* cache) {
	PacketCacheResult result = CacheList_Clear(cache->list);
	return result;
}

PacketCacheResult PacketCache_Get(PacketCache* cache, PacketCachePacket* input, PacketCachePacket* output) {
	PacketCacheEntry* entry = NULL;
	PacketCacheResult result = CacheHashMap_Get(cache->hashMap, input->keyLen, input->key, &entry);
	if (result != PCR_Success) {
		output->op = PCOP_Failure;
		return result;
	}

	output->op = PCOP_Success;
	output->valueLen = entry->dataLen;
	memcpy(output->value, entry->data, output->valueLen);

	result = CacheList_Promote(cache->list, entry);
	return result;
}

PacketCacheResult PacketCache_Set(PacketCache* cache, PacketCachePacket* input) {
	PacketCacheEntry* entry = NULL;
	PacketCacheResult result = CacheHashMap_Get(cache->hashMap, input->keyLen, input->key, &entry);
	if (entry) {
		memset(entry->data, 0, entry->dataLen); // clean slate
		entry->dataLen = entry->dataLen;
		memcpy(entry->data, input->value, entry->dataLen);
		return CacheList_Promote(cache->list, entry);
	}
	else {
		result = CacheList_Add(cache->list, input->expiration, input->valueLen, input->value, &entry, cache->capacity);
		if (result != PCR_Success)
			return result;

		result = CacheHashMap_Set(cache->hashMap, entry, input->keyLen, input->key);
		return result;
	}
}

PacketCacheResult PacketCache_Rem(PacketCache* cache, PacketCachePacket* input) {
	PacketCacheEntry* entry = NULL;
	PacketCacheResult result = CacheHashMap_Get(cache->hashMap, input->keyLen, input->key, &entry);
	if (result != PCR_Success)
		return PCR_NotFound;

	result = CacheHashMap_Rem(cache->hashMap, input->keyLen, input->key);
	if (result != PCR_Success)
		return result;

	result = CacheList_Rem(cache->list, entry);
	return result;
}
