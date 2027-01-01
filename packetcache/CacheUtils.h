#pragma once

#define PACKETCACHE_MIN_PACKET_SIZE (15U)
/*
sizeof(unsigned char) + // op
sizeof(unsigned long) + // ttl
sizeof(unsigned short) + // key len
sizeof(unsigned short) + // val len
sizeof(unsigned long);  // crc
*/

#define PACKETCACHE_MAX_PACKET_SIZE (512U)
// https://stackoverflow.com/questions/1098897/what-is-the-largest-safe-udp-packet-size-on-the-internet

typedef enum PacketCacheOp {
	PCOP_Get,
	PCOP_Put,
	PCOP_Delete,
	PCOP_Clear,

	PCOP_GetStats,
	PCOP_ClearStats,

	PCOP_Success,
	PCOP_NotFound,
	PCOP_Failure,
} PacketCacheOp;

typedef enum PacketCacheResult {
	PCR_Success,
	PCR_NotFound,
	PCR_MallocFail,
	PCR_DataTooBig,
	PCR_AssertionFailure,
	PCR_InvalidParam,
	PCR_InvalidResponse,
	PCR_Unimplemented,
} PacketCacheResult;

#define PCR_ASSERT(val, desired) \
	{ \
		PacketCacheResult obj_pcr_result = (val); \
		if (obj_pcr_result != desired) { \
			printf("Assertion Failure: %d is not %d; %s line %d\n", (int)obj_pcr_result, (int)desired, __FILE__, __LINE__); \
			assert(obj_pcr_result == desired); \
			return PCR_AssertionFailure; \
		} \
	}
