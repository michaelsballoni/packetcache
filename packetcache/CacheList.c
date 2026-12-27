#include "pch.h"
#include "CacheList.h"

PacketCacheResult CacheList_Init(PacketCacheList* list) {
	*list = (PacketCacheList){ 0 };
	return PCR_Success;
}

PacketCacheResult CacheList_Clear(PacketCacheList* list) {
	PacketCacheEntry* cur = list->head;
	while (cur) {
		PacketCacheEntry* next = cur->next;
		free(cur);
		cur = next;
	}
	*list = (PacketCacheList){ 0 };
	return PCR_Success;
}

PacketCacheResult CacheList_AddEntry
(
	PacketCacheList* list, 
	time_t expiration, 
	unsigned short keyLen,
	const unsigned char* key,
	unsigned short dataLen,
	const unsigned char* data,
	PacketCacheEntry** pEntry
) {
	*pEntry = NULL;

	if (keyLen + dataLen > PACKETCACHE_MAX_PACKET_SIZE)
		return PCR_DataTooBig;

	PCR_MALLOC(PacketCacheEntry);
	PacketCacheEntry* new_entry = obj;
	*new_entry = (PacketCacheEntry){ 
		.lastAccess = time(NULL), 
		.expiration = expiration, 
		.keyLen = keyLen, 
		.valueLen = dataLen 
	};
	memcpy(new_entry->data, key, keyLen);
	memcpy(new_entry->data + keyLen, data, dataLen);

	if (list->head)
	{
		list->head->prev = new_entry;
		new_entry->next = list->head;
	}
	list->head = new_entry;

	if (!list->tail)
		list->tail = new_entry;

	++list->count;
	*pEntry = new_entry;

	return PCR_Success;
}

PacketCacheResult CacheList_Promote(PacketCacheList* list, PacketCacheEntry* entry) {
	PacketCacheEntry* prev_neighbor = entry->prev;
	PacketCacheEntry* next_neighbor = entry->next;

	if (prev_neighbor)
		prev_neighbor->next = next_neighbor;

	if (next_neighbor)
		next_neighbor->prev = prev_neighbor;

	if (list->head)
	{
		list->head->prev = entry;

		entry->next = list->head;
		entry->prev = NULL;
	}
	list->head = entry;

	if (next_neighbor && !next_neighbor->next)
		list->tail = next_neighbor;
	else if (prev_neighbor && !prev_neighbor->next)
		list->tail = prev_neighbor;

	return PCR_Success;
}

PacketCacheResult CacheList_SetValue(PacketCacheList* list, PacketCacheEntry* entry, unsigned short dataLen, const unsigned char* data) {
	if (entry->keyLen + dataLen > PACKETCACHE_MAX_PACKET_SIZE)
		return PCR_DataTooBig;

	memcpy(entry->data + entry->keyLen, 0, entry->valueLen); // don't leave footprints from old values, leave key alone

	entry->lastAccess = time(NULL);

	entry->valueLen = dataLen;
	memcpy(entry->data + entry->keyLen, data, entry->valueLen);

	CacheList_Promote(list, entry);
	return PCR_Success;
}

PacketCacheResult CacheList_Rem(PacketCacheList* list, PacketCacheEntry* entry) {
	if (list->head == entry)
		list->head = entry->next;

	if (list->tail == entry)
		list->tail = entry->prev;

	if (entry->prev)
		entry->prev->next = entry->next;

	if (entry->next)
		entry->next->prev = entry->prev;

	if (list->count > 0)
		--list->count;

	memcpy(entry->data, 0, entry->keyLen + entry->valueLen); // don't leave footprints from old values
	free(entry);
	return PCR_Success;
}

/*
PacketCacheResult CacheList_Init(PacketCacheList* list);
PacketCacheResult CacheList_Clear(PacketCacheList* list);

PacketCacheResult CacheList_Add(PacketCacheList* list, time_t expiration, size_t dataLen, const unsigned char* data, PacketCacheEntry** entry, size_t targetSize);
PacketCacheResult CacheList_Promote(PacketCacheList* list, PacketCacheEntry* entry);
PacketCacheResult CacheList_GetData(PacketCacheList* list, PacketCacheEntry* entry, size_t* pDataLen, const unsigned char** pData);
PacketCacheResult CacheList_Set(PacketCacheList* list, PacketCacheEntry* entry, time_t expiration, size_t dataLen, const unsigned char* data); // returns false if data is too big
PacketCacheResult CacheList_Rem(PacketCacheList* list, PacketCacheEntry* entry);
*/

PacketCacheResult CacheList_SelfTest(void) {
#ifdef _DEBUG
	PacketCacheList list;
	PCR_ASSERT(CacheList_Init(&list), PCR_Success);
	PCR_ASSERT(CacheList_Clear(&list), PCR_Success);

	PCR_ASSERT(CacheList_Init(&list), PCR_Success);

	const char* test_key = "foobar";
	unsigned short test_key_len = (unsigned short)strlen(test_key);

	const char* test_value = "value1";
	unsigned short test_value_len = (unsigned short)strlen(test_value);

	PacketCacheEntry* entry = NULL;
	PCR_ASSERT(CacheList_AddEntry(&list, 3600, test_key_len, (const unsigned char*)test_key, test_value_len, (const unsigned char*)test_value, &entry), PCR_Success);

	const char* test_value2 = "value2";
	unsigned short test_value_len2 = (unsigned short)strlen(test_value2);
	PCR_ASSERT(CacheList_SetValue(&list, entry, test_value_len2, (const unsigned char*)test_value2), PCR_Success);

	PCR_ASSERT(CacheList_Rem(&list, entry), PCR_Success);

	PCR_ASSERT(CacheList_Clear(&list), PCR_Success);
#endif
	return PCR_Success;
}