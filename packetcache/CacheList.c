#include "CacheList.h"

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
		CacheEntry_Destroy(cur);
		free(cur);
		cur = next;
	}
	*list = (CacheList){ 0 };
}

void CacheList_Trim(CacheList* list, size_t targetSize) {
	while (list->size > targetSize && list->tail)
		CacheList_Remove(list, list->tail);
}

CacheEntry* CacheList_Add(CacheList* list, time_t expiration, size_t dataLen, unsigned char* data) {
	CacheEntry* new_entry = (CacheEntry*)malloc(sizeof(CacheEntry));
	CacheEntry_Init(new_entry, expiration, dataLen, data);

	if (list->head)
	{
		list->head->prev = new_entry;
		new_entry->next = list->head;
	}
	list->head = new_entry;

	if (!list->tail)
		list->tail = new_entry;

	list->size += CacheEntry_GetSize(new_entry);
	return new_entry;
}

unsigned char* CacheList_Get(CacheList* list, CacheEntry* entry, size_t* pDataLen) {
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

void CacheList_Set(CacheList* list, CacheEntry* entry, time_t expiration, size_t dataLen, unsigned char* data) {
	entry->lastAccess = time(NULL);

	size_t old_size = CacheEntry_GetSize(entry);

	entry->expiration = expiration;
	entry->dataLen = dataLen;
	free(entry->data);
	entry->data = data;

	long long size_change = (long long)CacheEntry_GetSize(entry) - old_size;
	if (-size_change > list->size) // shrunk by more than size
		list->size = 0;
	else
		list->size += size_change;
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

	size_t old_entry_size = CacheEntry_GetSize(entry);
	if (old_entry_size > list->size)
		list->size = 0;
	else
		list->size -= old_entry_size;

	free(entry);
}
