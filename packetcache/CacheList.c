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

PacketCacheResult CacheList_Add(PacketCacheList* list, time_t expiration, size_t dataLen, const unsigned char* data, PacketCacheEntry** pEntry, size_t targetSize) {
	*pEntry = NULL;

	if (dataLen > PACKETCACHE_MAX_PACKET_SIZE)
		return PCR_DataTooBig;

	while (list->count > targetSize && list->tail)
		CacheList_Rem(list, list->tail);

	PCR_MALLOC(PacketCacheEntry);
	PacketCacheEntry* new_entry = obj;
	*new_entry = (PacketCacheEntry){ .lastAccess = time(NULL), .expiration = expiration, .dataLen = dataLen };
	memcpy(new_entry->data, data, dataLen);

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

PacketCacheResult CacheList_GetData(PacketCacheList* list, PacketCacheEntry* entry, size_t* pDataLen, const unsigned char** pData) {
	*pDataLen = 0;
	pData = NULL;

	entry->lastAccess = time(NULL);
	if (list->head != entry)
		CacheList_Promote(list, entry);

	*pDataLen = entry->dataLen;
	*pData = entry->data;

	return PCR_Success;
}

PacketCacheResult CacheList_Set(PacketCacheList* list, PacketCacheEntry* entry, time_t expiration, size_t dataLen, const unsigned char* data) {
	memcpy(entry->data, 0, entry->dataLen); // don't leave footprints from old values

	entry->lastAccess = time(NULL);
	entry->expiration = expiration;
	entry->dataLen = dataLen;

	if (dataLen > PACKETCACHE_MAX_PACKET_SIZE)
		return PCR_DataTooBig;

	memcpy(entry->data, data, dataLen);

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

	free(entry);
	return PCR_Success;
}
