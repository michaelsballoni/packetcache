#include "CacheList.h"

#include <memory.h>
#include <stdio.h>
#include <stdlib.h>

void CacheList_Init(CacheList* list) {
	*list = (CacheList){ 0 };
}

void CacheList_Destroy(CacheList* list) {
	CacheList_Clear(list);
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

void CacheList_Trim(CacheList* list, size_t targetSize) {
	while (list->size > targetSize && list->tail)
		CacheList_Remove(list, list->tail);
}

CacheEntry* CacheList_Add(CacheList* list, time_t expiration, size_t dataLen, const unsigned char* data) {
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

	list->size += sizeof(CacheEntry);
	return new_entry;
}

const unsigned char* CacheList_Get(CacheList* list, CacheEntry* entry, size_t* pDataLen) {
	entry->lastAccess = time(NULL);

	if (list->head == entry)
		return entry->data;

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

	return entry->data;
}

void CacheList_Set(CacheList* list, CacheEntry* entry, time_t expiration, size_t dataLen, const unsigned char* data) {
	memcpy(entry->data, 0, entry->dataLen); // don't leave footprints from old values

	entry->lastAccess = time(NULL);
	entry->expiration = expiration;
	entry->dataLen = dataLen;

	if (dataLen > PACKETCACHE_MAX_PACKET_SIZE)
		printf("Data len exceeds cache entry buffer size (set)\n");
	else
		memcpy(entry->data, data, dataLen);
}

void CacheList_Remove(CacheList* list, CacheEntry* entry) {
	if (list->head == entry)
		list->head = entry->next;

	if (list->tail == entry)
		list->tail = entry->prev;

	if (entry->prev)
		entry->prev->next = entry->next;

	if (entry->next)
		entry->next->prev = entry->prev;

	if (sizeof(CacheEntry) > list->size)
		list->size = 0;
	else
		list->size -= sizeof(CacheEntry);

	free(entry);
}
