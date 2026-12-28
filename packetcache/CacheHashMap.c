#include "pch.h"
#include "CacheHashMap.h"

static void CacheBucket_Dump(PacketCacheBucket* bucket) {
	while (bucket != NULL) {
		printf("%s\n", bucket->key);
		bucket = bucket->next;
	}
}

static PacketCacheResult CacheBucket_Get
(
	PacketCacheBucket* bucket, 
	const size_t keyLen, 
	const unsigned char* key, 
	PacketCacheEntry** pEntry
) {
#ifdef _DEBUG
	printf("CacheBucket_Get\n");
	CacheBucket_Dump(bucket);
#endif
	*pEntry = NULL;
	while (bucket != NULL) {
		if (bucket->keyLen == keyLen && memcmp(bucket->key, key, bucket->keyLen) == 0) {
			*pEntry = bucket->entry;
			return PCR_Success;
		}
		bucket = bucket->next;
	}
	return PCR_NotFound;
}

static PacketCacheResult CacheBucket_Set
(
	PacketCacheBucket* bucket,
	PacketCacheEntry* entry,
	const size_t keyLen,
	const unsigned char* key
) {
#ifdef _DEBUG
	printf("CacheBucket_Set BEFORE\n");
	CacheBucket_Dump(bucket);
#endif
	PacketCacheBucket* first_bucket = bucket;
	PacketCacheBucket* last_bucket = bucket;
	while (bucket != NULL) {
		if (bucket->keyLen == keyLen && memcmp(bucket->key, key, bucket->keyLen) == 0) {
			bucket->entry = entry;
			return PCR_Success;
		}
		last_bucket = bucket;
		bucket = bucket->next;
	}
	
	PacketCacheBucket* new_bucket = NULL;
	if (last_bucket == first_bucket) {
		new_bucket = first_bucket;
	} 
	else {
		new_bucket = (PacketCacheBucket*)malloc(sizeof(PacketCacheBucket));
		if (new_bucket == NULL)
			return PCR_MallocFail;
	}
	*new_bucket = (PacketCacheBucket){ .next = NULL, .entry = entry, .keyLen = keyLen };
	memcpy(new_bucket->key, key, new_bucket->keyLen);
	if (new_bucket != first_bucket)
		last_bucket->next = new_bucket;
#ifdef _DEBUG
	printf("CacheBucket_Set AFTER\n");
	CacheBucket_Dump(bucket);
#endif
	return PCR_Success;
}

static PacketCacheResult CacheBucket_Remove(PacketCacheBucket* bucket, const size_t keyLen, const unsigned char* key) {
#ifdef _DEBUG
	printf("CacheBucket_Remove BEFORE\n");
	CacheBucket_Dump(bucket);
#endif
	PacketCacheBucket* prev_bucket = NULL;
	bool found = false;
	while (bucket != NULL) {
		if (bucket->keyLen == keyLen && memcmp(bucket->key, key, bucket->keyLen) == 0) {
			//free(bucket->entry); // FORNOW - Not this class to delete
			memset(bucket->key, 0, bucket->keyLen);
			*bucket = (PacketCacheBucket){ .entry = NULL, .keyLen = 0 };
			if (prev_bucket) {
				prev_bucket->next = bucket->next;
				free(bucket);
			}
			found = true;
			break;
		}
		prev_bucket = bucket;
		bucket = bucket->next;
	}
#ifdef _DEBUG
	printf("CacheBucket_Remove AFTER\n");
	CacheBucket_Dump(bucket);
#endif
	return found ? PCR_Success : PCR_NotFound;
}

static PacketCacheResult CacheBucket_SelfTest(void) {
	printf("CacheBucket_SelfTest...\n");
	PacketCacheBucket bucket;
	memset(&bucket, 0, sizeof(bucket));

	const char* test_key = "foobar";
	size_t test_len = strlen(test_key);
	
	PacketCacheEntry* get_entry = NULL;
	PCR_ASSERT(CacheBucket_Get(&bucket, test_len, (const unsigned char*)test_key, &get_entry), PCR_NotFound);

	PacketCacheEntry* set_entry = (PacketCacheEntry*)malloc(sizeof(PacketCacheEntry));
	if (set_entry == NULL)
		return PCR_MallocFail;
	memset(set_entry, 0, sizeof(PacketCacheEntry));
	set_entry->keyLen = (unsigned short)test_len;
	memcpy(set_entry->data, test_key, test_len);
	PCR_ASSERT(CacheBucket_Set(&bucket, set_entry, test_len, (const unsigned char*)test_key), PCR_Success);
	PCR_ASSERT(CacheBucket_Get(&bucket, test_len, (const unsigned char*)test_key, &get_entry), PCR_Success);
	PacketCacheResult get_result = get_entry == set_entry ? PCR_Success : PCR_AssertionFailure;
	PCR_ASSERT(get_result, PCR_Success);

	const char* test_key2 = "bletmonkey";
	size_t test_len2 = strlen(test_key2);
	PacketCacheEntry* get_entry2 = NULL;
	PCR_ASSERT(CacheBucket_Get(&bucket, test_len2, (const unsigned char*)test_key2, &get_entry2), PCR_NotFound);

	PacketCacheEntry* set_entry2 = (PacketCacheEntry*)malloc(sizeof(PacketCacheEntry));
	if (set_entry2 == NULL)
		return PCR_MallocFail;
	memset(set_entry2, 0, sizeof(PacketCacheEntry));
	set_entry->keyLen = (unsigned short)test_len2;
	memcpy(set_entry->data, test_key2, test_len2);
	PCR_ASSERT(CacheBucket_Set(&bucket, set_entry2, test_len2, (const unsigned char*)test_key2), PCR_Success);
	PCR_ASSERT(CacheBucket_Get(&bucket, test_len, (const unsigned char*)test_key, &get_entry), PCR_Success);
	get_result = get_entry == set_entry ? PCR_Success : PCR_AssertionFailure;
	PCR_ASSERT(get_result, PCR_Success);

	PCR_ASSERT(CacheBucket_Get(&bucket, test_len2, (const unsigned char*)test_key2, &get_entry2), PCR_Success);
	PacketCacheResult get_result2 = get_entry2 == set_entry2 ? PCR_Success : PCR_AssertionFailure;
	PCR_ASSERT(get_result2, PCR_Success);

	PCR_ASSERT(CacheBucket_Remove(&bucket, test_len2, (const unsigned char*)test_key2), PCR_Success);
	PCR_ASSERT(CacheBucket_Get(&bucket, test_len2, (const unsigned char*)test_key2, &get_entry2), PCR_NotFound);

	PCR_ASSERT(CacheBucket_Remove(&bucket, test_len, (const unsigned char*)test_key), PCR_Success);
	PCR_ASSERT(CacheBucket_Get(&bucket, test_len, (const unsigned char*)test_key, &get_entry), PCR_NotFound);

	printf("...CacheBucket_SelfTest completes\n");
	return PCR_Success;
}

// Cloned from smasher MurmurHash2.  More info: https://en.wikipedia.org/wiki/MurmurHash
static unsigned long HashBytes(unsigned long dataLen, const unsigned char* data) {
	const unsigned long m = 0x5bd1e995;
	const int r = 24;

	unsigned long seed = 0;

	unsigned long h = seed ^ dataLen;

	while (dataLen >= 4)
	{
		unsigned long k = *(unsigned long*)data;

		k *= m;
		k ^= k >> r;
		k *= m;

		h *= m;
		h ^= k;

		data += 4;
		dataLen -= 4;
	}

	switch (dataLen)
	{
	case 3: h ^= data[2] << 16;
	case 2: h ^= data[1] << 8;
	case 1: h ^= data[0];
		h *= m;
	};

	h ^= h >> 13;
	h *= m;
	h ^= h >> 15;

	return h;
}

PacketCacheResult CacheHashMap_Init(PacketCacheHashMap* hash, size_t capacity) {
	hash->bucketCount = capacity;

	size_t hash_bucket_memsize = sizeof(PacketCacheBucket) * hash->bucketCount;
	hash->buckets = (PacketCacheBucket*)malloc(hash_bucket_memsize);
	if (hash->buckets == NULL)
		return PCR_MallocFail;
	memset((void*)hash->buckets, 0, hash_bucket_memsize);
	return PCR_Success;
}

PacketCacheResult CacheHashMap_Clear(PacketCacheHashMap* hash) {
	for (size_t b = 0; b < hash->bucketCount; ++b) {
		PacketCacheBucket* bucket = hash->buckets[b].next;
		while (bucket) {
			PacketCacheBucket* next = bucket->next;
			free(bucket);
			bucket = next;
		}
	}

	size_t hash_bucket_memsize = sizeof(PacketCacheBucket) * hash->bucketCount;
	memset((void*)hash->buckets, 0, hash_bucket_memsize);
	return PCR_Success;
}

inline PacketCacheBucket* CacheHashMap_GetBucket(PacketCacheHashMap* hash, const size_t keyLen, const unsigned char* key) {
	return &hash->buckets[HashBytes((unsigned long)keyLen, key) % hash->bucketCount];
}

PacketCacheResult CacheHashMap_Get(PacketCacheHashMap* hash, const size_t keyLen, const unsigned char* key, PacketCacheEntry** pEntry) {
	*pEntry = NULL;
	PacketCacheBucket* bucket = CacheHashMap_GetBucket(hash, keyLen, key);
	PacketCacheResult result = CacheBucket_Get(bucket, keyLen, key, pEntry);
	return result;
}

PacketCacheResult CacheHashMap_Set(PacketCacheHashMap* hash, PacketCacheEntry* entry, const size_t keyLen, const unsigned char* key) {
	PacketCacheBucket* bucket = CacheHashMap_GetBucket(hash, keyLen, key);
	PacketCacheResult result = CacheBucket_Set(bucket, entry, keyLen, key);
	return result;
}

PacketCacheResult CacheHashMap_Rem(PacketCacheHashMap* hash, const size_t keyLen, const unsigned char* key) {
	PacketCacheBucket* bucket = CacheHashMap_GetBucket(hash, keyLen, key);
	PacketCacheResult result = CacheBucket_Remove(bucket, keyLen, key);
	return result;
}

PacketCacheResult CacheHashMap_SelfTest(void) {
#ifdef _DEBUG
	PacketCacheResult result = CacheBucket_SelfTest();
	if (result != PCR_Success)
		return result;

	printf("CacheHashMap_SelfTest...\n");

	PacketCacheHashMap hash;
	CacheHashMap_Init(&hash, 2);

	const char* test_key = "foobar";
	size_t test_len = strlen(test_key);

	PacketCacheEntry* get_entry = NULL;
	PCR_ASSERT(CacheHashMap_Get(&hash, test_len, (const unsigned char*)test_key, &get_entry), PCR_NotFound);

	PacketCacheEntry* set_entry = (PacketCacheEntry*)malloc(sizeof(PacketCacheEntry));
	if (set_entry == NULL)
		return PCR_MallocFail;
	memset(set_entry, 0, sizeof(PacketCacheEntry));
	set_entry->keyLen = (unsigned short)test_len;
	memcpy(set_entry->data, test_key, test_len);
	PCR_ASSERT(CacheHashMap_Set(&hash, set_entry, test_len, (const unsigned char*)test_key), PCR_Success);
	PCR_ASSERT(CacheHashMap_Get(&hash, test_len, (const unsigned char*)test_key, &get_entry), PCR_Success);
	PacketCacheResult get_result = get_entry == set_entry ? PCR_Success : PCR_AssertionFailure;
	PCR_ASSERT(get_result, PCR_Success);

	const char* test_key2 = "bletmonkey";
	size_t test_len2 = strlen(test_key2);
	PacketCacheEntry* set_entry2 = (PacketCacheEntry*)malloc(sizeof(PacketCacheEntry));
	if (set_entry2 == NULL)
		return PCR_MallocFail;
	memset(set_entry2, 0, sizeof(PacketCacheEntry));
	set_entry2->keyLen = (unsigned short)test_len2;
	memcpy(set_entry2->data, test_key2, test_len2);
	PacketCacheEntry* get_entry2 = NULL;
	PCR_ASSERT(CacheHashMap_Get(&hash, test_len2, (const unsigned char*)test_key2, &get_entry2), PCR_NotFound);
	PCR_ASSERT(CacheHashMap_Set(&hash, set_entry2, test_len2, (const unsigned char*)test_key2), PCR_Success);
	PCR_ASSERT(CacheHashMap_Get(&hash, test_len2, (const unsigned char*)test_key2, &get_entry2), PCR_Success);
	PacketCacheResult get_result2 = get_entry2 == set_entry2 ? PCR_Success : PCR_AssertionFailure;
	PCR_ASSERT(get_result2, PCR_Success);

	PCR_ASSERT(CacheHashMap_Rem(&hash, test_len2, (const unsigned char*)test_key2), PCR_Success);
	PCR_ASSERT(CacheHashMap_Rem(&hash, test_len2, (const unsigned char*)test_key2), PCR_NotFound);
	PCR_ASSERT(CacheHashMap_Get(&hash, test_len, (const unsigned char*)test_key, &get_entry), PCR_Success);
	get_result = get_entry == set_entry ? PCR_Success : PCR_AssertionFailure;
	PCR_ASSERT(get_result, PCR_Success);

	CacheHashMap_Clear(&hash);
	PCR_ASSERT(CacheHashMap_Get(&hash, test_len, (const unsigned char*)test_key, &get_entry), PCR_NotFound);
	printf("...CacheHashMap_SelfTest completes\n");
#endif
	return PCR_Success;
}