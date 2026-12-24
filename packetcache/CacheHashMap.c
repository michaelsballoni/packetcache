#include "pch.h"
#include "CacheHashMap.h"

static PacketCacheResult CacheBucket_Get(PacketCacheBucket* bucket, const size_t keyLen, const unsigned char* key, PacketCacheEntry** pEntry) {
	*pEntry = NULL;
	while (bucket != NULL) {
		if (bucket->keyLen == keyLen && memcmp(bucket->key, key, bucket->keyLen) == 0) {
			*pEntry = bucket->entry;
			return PCR_Success;
		}
		else
			bucket = bucket->next;
	}
	return PCR_NotFound;
}

static PacketCacheResult CacheBucket_Set(PacketCacheBucket* bucket, PacketCacheEntry* entry, const size_t keyLen, const unsigned char* key) {
	PacketCacheBucket* tail_bucket = bucket;
	while (bucket != NULL) {
		if (bucket->keyLen == keyLen && memcmp(bucket->key, key, bucket->keyLen) == 0) {
			free(bucket->entry);
			bucket->entry = entry;
			return PCR_Success;
		}
		tail_bucket = bucket;
		bucket = bucket->next;
	}
	
	PCR_MALLOC(PacketCacheBucket);
	tail_bucket = obj;
	*tail_bucket = (PacketCacheBucket){ .next = NULL, .entry = entry, .keyLen = keyLen };
	memcpy(tail_bucket->key, key, tail_bucket->keyLen);

	return PCR_Success;
}

static PacketCacheResult CacheBucket_Remove(PacketCacheBucket* bucket, const size_t keyLen, const unsigned char* key) {
	PacketCacheBucket* prev_bucket = NULL;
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
			return PCR_Success;
		}
		prev_bucket = bucket;
		bucket = bucket->next;
	}
	return PCR_NotFound;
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
