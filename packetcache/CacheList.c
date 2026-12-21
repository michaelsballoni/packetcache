#include "pch.h"
#include "CacheList.h"

void CacheList_Init(CacheList* list) {
	*list = (CacheList){ 0 };
}

void CacheList_Clear(CacheList* list) {
	CacheEntry* cur = list->head;
	while (cur) {
		CacheEntry* next = cur->next;
		free(cur);
		cur = next;
	}
	*list = (CacheList){ 0 };
}

CacheEntry* CacheList_Add(CacheList* list, time_t expiration, size_t dataLen, const unsigned char* data, size_t targetSize) {
	while (list->count > targetSize && list->tail)
		CacheList_Rem(list, list->tail);

	CacheEntry* new_entry = (CacheEntry*)malloc(sizeof(CacheEntry));
	*new_entry = (CacheEntry){ .lastAccess = time(NULL), .expiration = expiration, .dataLen = dataLen };

	if (dataLen > PACKETCACHE_MAX_PACKET_SIZE)
		printf("Data len exceeds cache entry buffer size (add)\n");
	else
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
	return new_entry;
}

void CacheList_Promote(CacheList* list, CacheEntry* entry) {
	CacheEntry* prev_neighbor = entry->prev;
	CacheEntry* next_neighbor = entry->next;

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
}

const unsigned char* CacheList_GetData(CacheList* list, CacheEntry* entry, size_t* pDataLen) {
	entry->lastAccess = time(NULL);
	if (list->head != entry)
		CacheList_Promote(list, entry);
	return entry->data;
}

bool CacheList_Set(CacheList* list, CacheEntry* entry, time_t expiration, size_t dataLen, const unsigned char* data) {
	memcpy(entry->data, 0, entry->dataLen); // don't leave footprints from old values

	entry->lastAccess = time(NULL);
	entry->expiration = expiration;
	entry->dataLen = dataLen;

	if (dataLen > PACKETCACHE_MAX_PACKET_SIZE)
		return false;
	else
		memcpy(entry->data, data, dataLen);

	CacheList_Promote(list, entry);
	return true;
}

void CacheList_Rem(CacheList* list, CacheEntry* entry) {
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
}
