#include "pch.h"
#include "CacheBucket.h"

PacketCacheResult CacheBucket_Get
(
	PacketCacheBucket* bucket,
	const size_t keyLen,
	const unsigned char* key,
	PacketCacheEntry** pEntry
) {
	CacheBucket_Dump("CacheBucket_Get", bucket);
	*pEntry = NULL;
	while (bucket != NULL) {
		if (bucket->keyLen == keyLen && memcmp(bucket->key, key, bucket->keyLen) == 0) {
			*pEntry = bucket->entry;
			break;
		}
		bucket = bucket->next;
	}
	return *pEntry ? PCR_Success : PCR_NotFound;
}

PacketCacheResult CacheBucket_Set
(
	PacketCacheBucket** bucket,
	PacketCacheEntry* entry,
	const size_t keyLen,
	const unsigned char* key
) {
	CacheBucket_Dump("CacheBucket_Set BEFORE", *bucket);
	PacketCacheBucket* first_bucket = *bucket;
	PacketCacheBucket* cur_bucket = *bucket;
	PacketCacheBucket* last_bucket = *bucket;
	while (cur_bucket != NULL) {
		if (cur_bucket->keyLen == keyLen && memcmp(cur_bucket->key, key, cur_bucket->keyLen) == 0) {
			cur_bucket->entry = entry;
			return PCR_Success;
		}
		last_bucket = cur_bucket;
		cur_bucket = cur_bucket->next;
	}

	PacketCacheBucket* new_bucket = (PacketCacheBucket*)malloc(sizeof(PacketCacheBucket));
	if (new_bucket == NULL)
		return PCR_MallocFail;
	*new_bucket = (PacketCacheBucket){ .next = NULL, .entry = entry, .keyLen = keyLen };
	memcpy(new_bucket->key, key, new_bucket->keyLen);

	if (last_bucket)
		last_bucket->next = new_bucket;
	
	if (*bucket == NULL)
		*bucket = new_bucket;

	CacheBucket_Dump("CacheBucket_Set AFTER", first_bucket);
	return PCR_Success;
}

PacketCacheResult CacheBucket_Remove
(
	PacketCacheBucket** bucket,
	const size_t keyLen,
	const unsigned char* key
) {
	CacheBucket_Dump("CacheBucket_Remove BEFORE", *bucket);
	PacketCacheBucket* first_bucket = *bucket;
	PacketCacheBucket* cur_bucket = *bucket;
	PacketCacheBucket* prev_bucket = NULL;
	bool found = false;
	while (cur_bucket != NULL) {
		if (cur_bucket->keyLen == keyLen && memcmp(cur_bucket->key, key, cur_bucket->keyLen) == 0) {
			found = true;
			break;
		}
		prev_bucket = cur_bucket;
		cur_bucket = cur_bucket->next;
	}

	if (found) {
		memset(cur_bucket->key, 0, cur_bucket->keyLen); // wipe the key

		if (prev_bucket)
			prev_bucket->next = cur_bucket->next;

		if (cur_bucket == first_bucket)
			*bucket = cur_bucket->next;

		free(cur_bucket);
	}
	CacheBucket_Dump("CacheBucket_Remove AFTER", *bucket);
	return found ? PCR_Success : PCR_NotFound;
}

PacketCacheResult CacheBucket_SelfTest(void) {
	printf("CacheBucket_SelfTest...\n");
	PacketCacheBucket* bucket = NULL;

	const char* test_key = "foobar";
	size_t test_len = strlen(test_key);

	PacketCacheEntry* get_entry = NULL;
	PCR_ASSERT(CacheBucket_Get(bucket, test_len, (const unsigned char*)test_key, &get_entry), PCR_NotFound);

	PacketCacheEntry* set_entry = (PacketCacheEntry*)malloc(sizeof(PacketCacheEntry));
	if (set_entry == NULL)
		return PCR_MallocFail;
	memset(set_entry, 0, sizeof(PacketCacheEntry));
	set_entry->keyLen = (unsigned short)test_len;
	memcpy(set_entry->data, test_key, test_len);
	PCR_ASSERT(CacheBucket_Set(&bucket, set_entry, test_len, (const unsigned char*)test_key), PCR_Success);
	PCR_ASSERT(CacheBucket_Get(bucket, test_len, (const unsigned char*)test_key, &get_entry), PCR_Success);
	PacketCacheResult get_result = get_entry == set_entry ? PCR_Success : PCR_AssertionFailure;
	PCR_ASSERT(get_result, PCR_Success);

	const char* test_key2 = "bletmonkey";
	size_t test_len2 = strlen(test_key2);
	PacketCacheEntry* get_entry2 = NULL;
	PCR_ASSERT(CacheBucket_Get(bucket, test_len2, (const unsigned char*)test_key2, &get_entry2), PCR_NotFound);

	PacketCacheEntry* set_entry2 = (PacketCacheEntry*)malloc(sizeof(PacketCacheEntry));
	if (set_entry2 == NULL)
		return PCR_MallocFail;
	memset(set_entry2, 0, sizeof(PacketCacheEntry));
	set_entry->keyLen = (unsigned short)test_len2;
	memcpy(set_entry->data, test_key2, test_len2);
	PCR_ASSERT(CacheBucket_Set(&bucket, set_entry2, test_len2, (const unsigned char*)test_key2), PCR_Success);
	PCR_ASSERT(CacheBucket_Get(bucket, test_len, (const unsigned char*)test_key, &get_entry), PCR_Success);
	get_result = get_entry == set_entry ? PCR_Success : PCR_AssertionFailure;
	PCR_ASSERT(get_result, PCR_Success);

	PCR_ASSERT(CacheBucket_Get(bucket, test_len2, (const unsigned char*)test_key2, &get_entry2), PCR_Success);
	PacketCacheResult get_result2 = get_entry2 == set_entry2 ? PCR_Success : PCR_AssertionFailure;
	PCR_ASSERT(get_result2, PCR_Success);

	PCR_ASSERT(CacheBucket_Remove(&bucket, test_len2, (const unsigned char*)test_key2), PCR_Success);
	PCR_ASSERT(CacheBucket_Get(bucket, test_len2, (const unsigned char*)test_key2, &get_entry2), PCR_NotFound);

	PCR_ASSERT(CacheBucket_Remove(&bucket, test_len, (const unsigned char*)test_key), PCR_Success);
	PCR_ASSERT(CacheBucket_Get(bucket, test_len, (const unsigned char*)test_key, &get_entry), PCR_NotFound);

	printf("...CacheBucket_SelfTest completes\n");
	return PCR_Success;
}
