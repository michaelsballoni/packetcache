#pragma once

#include "CacheUtils.h"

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

// pack packet data into output byte array ready for sending
const char* CachePacket_Pack(PacketCachePacket* p, unsigned char* output, size_t* pOutputLen);

// given a byte array from a recvd packet, parse packet fields out into the output packet
const char* CachePacket_Parse(const unsigned char* input, size_t inputLen, PacketCachePacket* p);

// summarize a packet for debugging
void CachePacket_ToString(PacketCachePacket* p, char* output, size_t bufferLen);

PacketCacheResult CachePacket_SelfTest(void);
