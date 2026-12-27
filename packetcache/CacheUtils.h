#pragma once

typedef enum PacketCacheResult {
	PCR_Success,
	PCR_NotFound,
	PCR_MallocFail,
	PCR_DataTooBig,
	PCR_AssertionFailure,
	PCR_InvalidParam,
	PCR_InvalidResponse,
} PacketCacheResult;

#define PCR_MALLOC(T) \
	T* obj = (T*)malloc(sizeof(T)); \
	{ if (obj == NULL) return PCR_MallocFail; }

#define PCR_ASSERT(val, desired) \
	{ \
		PacketCacheResult obj_pcr_result = (val); \
		if (obj_pcr_result != desired) { \
			printf("Assertion Failure: %d is not %d; %s line %d\n", (int)obj_pcr_result, (int)desired, __FILE__, __LINE__); \
			return PCR_AssertionFailure; \
		} \
	}
