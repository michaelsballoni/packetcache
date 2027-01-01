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

typedef struct PacketCachePacket
{
	PacketCacheOp op;
	time_t expiration;

	unsigned short keyLen;
	unsigned char key[PACKETCACHE_MAX_PACKET_SIZE];

	unsigned short valueLen;
	unsigned char value[PACKETCACHE_MAX_PACKET_SIZE];
} PacketCachePacket;

inline void CachePacket_Init(PacketCachePacket* packet) {
	*packet = (PacketCachePacket){ 0 };
}

// pack the packet data into the output byte array, ready for sending
const char* CachePacket_Pack(PacketCachePacket* p, unsigned char* output, size_t* outputLen);

// given a byte array from a recvd packet, parse fields out into the output packet
const char* CachePacket_Parse(const unsigned char* input, size_t inputLen, PacketCachePacket* p);

// summarize a packet for debugging
void CachePacket_ToString(PacketCachePacket* p, char* output, size_t bufferLen);