#include "pch.h"
#include "PacketCache.h"

PacketCacheResult PacketCache_Init(PacketCache* cache, size_t capacity) {
	if (capacity == 0)
		return PCR_InvalidParam;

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
	if (result != PCR_Success)
		return result;

	result = CacheHashMap_Clear(cache->hashMap);
	return result;
}

PacketCacheResult PacketCache_Get(PacketCache* cache, const PacketCachePacket* input, PacketCachePacket* output) {
	PacketCacheEntry* entry = NULL;
	PacketCacheResult result = CacheHashMap_Get(cache->hashMap, input->keyLen, input->key, &entry);
	if (result != PCR_Success) {
		output->op = PCOP_Failure;
		return result;
	}

	output->op = PCOP_Success;
	output->valueLen = entry->valueLen;
	memcpy(output->value, entry->data + entry->keyLen, output->valueLen);

	result = CacheList_Promote(cache->list, entry);
	return result;
}

PacketCacheResult PacketCache_Set(PacketCache* cache, const PacketCachePacket* input) {
	PacketCacheEntry* entry = NULL;
	PacketCacheResult result = CacheHashMap_Get(cache->hashMap, input->keyLen, input->key, &entry);
	if (entry) {
		if (entry->keyLen + input->valueLen > PACKETCACHE_MAX_PACKET_SIZE)
			return PCR_DataTooBig;

		memset(entry->data + entry->keyLen, 0, entry->valueLen); // clean slate, leave key alone
		entry->valueLen = input->valueLen;
		memcpy(entry->data + entry->keyLen, input->value, entry->valueLen);
		return CacheList_Promote(cache->list, entry);
	}

	while (cache->list->count > cache->capacity && cache->list->tail) {
		PacketCacheEntry* tail_entry = cache->list->tail;

		result = CacheHashMap_Rem(cache->hashMap, tail_entry->keyLen, tail_entry->data);
		if (result != PCR_Success)
			return result;

		result = CacheList_Rem(cache->list, tail_entry);
		if (result != PCR_Success)
			return result;
	}

	result = 
		CacheList_AddEntry
		(
			cache->list, 
			input->expiration, 
			input->keyLen, 
			input->key, 
			input->valueLen, 
			input->value, 
			&entry
		);
	if (result != PCR_Success)
		return result;

	result = CacheHashMap_Set(cache->hashMap, entry, input->keyLen, input->key);
	return result;
}

PacketCacheResult PacketCache_Rem(PacketCache* cache, const PacketCachePacket* input) {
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

PacketCacheResult PacketCache_HandleInput(PacketCache* cache, const PacketCachePacket* input, PacketCachePacket* output) {
	if (input->op == PCOP_Get) // very likely!
		return PacketCache_Get(cache, input, output);

	*output = (PacketCachePacket){ .op = PCOP_Success };
	// FORNOW - Set the return values into the output packet
	switch (input->op) {
	case PCOP_Put:
		return PacketCache_Set(cache, input);
	case PCOP_Delete:
		return PacketCache_Rem(cache, input);
	case PCOP_Clear:
		return PacketCache_Clear(cache);
	default:
		return PCR_Unimplemented;
	}
}

PacketCacheResult PacketCache_SelfTest(void) {
#ifdef _DEBUG
	PacketCacheResult result = PCR_AssertionFailure;

	result = CachePacket_SelfTest();
	if (result != PCR_Success)
		return result;

	result = CacheList_SelfTest();
	if (result != PCR_Success)
		return result;

	result = CacheHashMap_SelfTest();
	if (result != PCR_Success)
		return result;

	printf("PacketCache_SelfTest...\n");

	printf("invalid init...\n");
	{
		PacketCache cache;
		PCR_ASSERT(PacketCache_Init(&cache, 0), PCR_InvalidParam);
	}

	printf("init and clean...\n");
	{
		PacketCache cache;
		PCR_ASSERT(PacketCache_Init(&cache, 1), PCR_Success);
		PCR_ASSERT(PacketCache_Clear(&cache), PCR_Success);
	}

	printf("get set get rem get...\n");
	{
		PacketCache cache;
		PCR_ASSERT(PacketCache_Init(&cache, 1), PCR_Success);

		const char* test_key = "foobar";
		const char* test_val = "bletmonkey";

		PacketCachePacket input;
		PacketCachePacket output;

		CachePacket_Init(&input);
		input.op = PCOP_Get;
		input.keyLen = (unsigned short)strlen(test_key);
		memcpy(input.key, test_key, input.keyLen);

		CachePacket_Init(&output);

		PCR_ASSERT(PacketCache_Get(&cache, &input, &output), PCR_NotFound);

		input.op = PCOP_Put;
		input.valueLen = (unsigned short)strlen(test_val);
		memcpy(input.value, test_val, input.valueLen);

		CachePacket_Init(&output);
		PCR_ASSERT(PacketCache_Set(&cache, &input), PCR_Success);

		CachePacket_Init(&input);
		input.op = PCOP_Get;
		input.keyLen = (unsigned short)strlen(test_key);
		memcpy(input.key, test_key, input.keyLen);
		PCR_ASSERT(PacketCache_Get(&cache, &input, &output), PCR_Success);
		bool value_matches = 
			output.valueLen == strlen(test_val) && memcmp(output.value, test_val, strlen(test_val)) == 0;
		PacketCacheResult
			match_result = value_matches ? PCR_Success : PCR_AssertionFailure;
		PCR_ASSERT(match_result, PCR_Success);
	}

	printf("...PacketCache_SelfTest completes\n");
#endif
	return PCR_Success;
}
