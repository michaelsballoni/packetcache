#include "pch.h"
#include "CacheHashMap.h"

CacheEntry* CacheBucket_Get(CacheBucket* bucket, const size_t keyLen, const unsigned char* key) {
	while (bucket != NULL) {
		if (bucket->keyLen == keyLen && memcmp(bucket->key, key, bucket->keyLen) == 0)
			return bucket->entry;
		else
			bucket = bucket->next;
	}
	return NULL;
}

void CacheBucket_Set(CacheBucket* bucket, CacheEntry* entry, const size_t keyLen, const unsigned char* key) {
	CacheBucket* tail_bucket = bucket;
	while (bucket != NULL) {
		if (bucket->keyLen == keyLen && memcmp(bucket->key, key, bucket->keyLen) == 0) {
			free(bucket->entry);
			bucket->entry = entry;
			return;
		}
		tail_bucket = bucket;
		bucket = bucket->next;
	}

	tail_bucket = (CacheBucket*)malloc(sizeof(CacheBucket));
	*tail_bucket = (CacheBucket){ .next = NULL, .entry = entry, .keyLen = keyLen };
	memcpy(tail_bucket->key, key, tail_bucket->keyLen);
}

void CacheBucket_Remove(CacheBucket* bucket, const size_t keyLen, const unsigned char* key) {
	CacheBucket* prev_bucket = NULL;
	while (bucket != NULL) {
		if (bucket->keyLen == keyLen && memcmp(bucket->key, key, bucket->keyLen) == 0) {
			free(bucket->entry);
			bucket->entry = NULL;

			memset(bucket->key, 0, bucket->keyLen);
			bucket->keyLen = 0;

			if (prev_bucket) {
				prev_bucket->next = bucket->next;
				free(bucket);
			}
			return;
		}
		prev_bucket = bucket;
		bucket = bucket->next;
	}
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

void CacheHashMap_Init(CacheHashMap* hash, size_t capacity) {
	hash->bucketCount = capacity;

	size_t hash_bucket_memsize = sizeof(CacheBucket) * hash->bucketCount;
	hash->buckets = (CacheBucket*)malloc(hash_bucket_memsize);
	memset((void*)hash->buckets, 0, hash_bucket_memsize);
}

void CacheHashMap_Clear(CacheHashMap* hash) {
	for (size_t b = 0; b < hash->bucketCount; ++b) {
		CacheBucket* bucket = hash->buckets[b].next;
		while (bucket) {
			CacheBucket* next = bucket->next;
			free(bucket);
			bucket = bucket->next;
		}
	}

	size_t hash_bucket_memsize = sizeof(CacheBucket) * hash->bucketCount;
	memset((void*)hash->buckets, 0, hash_bucket_memsize);
}

inline CacheBucket* CacheHashMap_GetBucket(CacheHashMap* hash, const size_t keyLen, const unsigned char* key) {
	return &hash->buckets[HashBytes((unsigned long)keyLen, key) % hash->bucketCount];
}

CacheEntry* CacheHashMap_Get(CacheHashMap* hash, const size_t keyLen, const unsigned char* key) {
	CacheBucket* bucket = CacheHashMap_GetBucket(hash, keyLen, key);
	return CacheBucket_Get(bucket, keyLen, key);
}

void CacheHashMap_Set(CacheHashMap* hash, CacheEntry* entry, const size_t keyLen, const unsigned char* key) {
	CacheBucket* bucket = CacheHashMap_GetBucket(hash, keyLen, key);
	CacheBucket_Set(bucket, entry, keyLen, key);
}

void CacheHashMap_Rem(CacheHashMap* hash, const size_t keyLen, const unsigned char* key) {
	CacheBucket* bucket = CacheHashMap_GetBucket(hash, keyLen, key);
	CacheBucket_Remove(bucket, keyLen, key);
}
