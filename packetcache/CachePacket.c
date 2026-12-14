#include "CachePacket.h"
#include "CacheUtils.h"

#include "zlib.h"

#pragma comment(lib, "Ws2_32.lib")

#ifdef WIN32
#include <winsock2.h>
#include <windows.h>
#endif

unsigned long CrcBytes(const unsigned char* data, unsigned long dataLen) {
	unsigned int crc = crc32(0L, Z_NULL, 0);
	return crc32(crc, data, dataLen);
}

const char* CachePacket_Pack(CachePacket* p, unsigned char* output, size_t* outputLen) {
	*outputLen = 0;

	if ((PACKETCACHE_MIN_PACKET_SIZE + p->keyLen + p->valueLen) > PACKETCACHE_MAX_PACKET_SIZE)
		return "too much data";

	output[*outputLen++] = (unsigned char)p->op;

	unsigned long ttl_net = htonl((unsigned long)p->expiration);
	unsigned char* ttl_data = (unsigned char*)&ttl_net;
	output[*outputLen++] = ttl_data[0];
	output[*outputLen++] = ttl_data[1];
	output[*outputLen++] = ttl_data[2];
	output[*outputLen++] = ttl_data[3];

	unsigned short key_len_net = htons((unsigned short)p->keyLen);
	unsigned char* key_len_data = (unsigned char*)&key_len_net;
	output[*outputLen++] = key_len_data[0];
	output[*outputLen++] = key_len_data[1];
	memcpy(output + *outputLen, p->key, p->keyLen);
	outputLen += p->keyLen;

	unsigned short value_len_net = htons((unsigned short)p->valueLen);
	unsigned char* value_len_data = (unsigned char*)&value_len_net;
	output[*outputLen++] = value_len_data[0];
	output[*outputLen++] = value_len_data[1];
	memcpy(output + *outputLen, p->value, p->valueLen);
	outputLen += p->valueLen;

	const unsigned long crc_value = CrcBytes(output, (unsigned long)*outputLen);
	const unsigned long crc_net = htonl(crc_value);
	const unsigned char* crc_data = (unsigned char*)&crc_net;
	output[*outputLen++] = crc_data[0];
	output[*outputLen++] = crc_data[1];
	output[*outputLen++] = crc_data[2];
	output[*outputLen++] = crc_data[3];

	return NULL;
}

const char* CachePacket_Parse(const unsigned char* input, size_t inputLen, CachePacket* p) {
	CachePacket_Init(p);

	if (inputLen < PACKETCACHE_MIN_PACKET_SIZE)
		return "too small";
	else if (inputLen > PACKETCACHE_MAX_PACKET_SIZE)
		return "too big";

	const unsigned long crc_computed = CrcBytes(input, (unsigned char)inputLen - sizeof(unsigned long));
	const unsigned long crc_given = ntohl((u_long)*(const unsigned long*)(input + inputLen - sizeof(unsigned long)));
	if (crc_given != crc_computed)
		return "checksum mismatch";

	size_t idx = 0;
	p->op = (PacketCacheOp)input[idx++];

	const unsigned long ttl = ntohl((u_long)*(const unsigned long*)(input + idx));
	idx += sizeof(ttl);
	p->expiration = time(NULL) + ttl;

	const u_short key_len = ntohs((u_long)*(const unsigned short*)(input + idx));
	idx += sizeof(key_len);
	if (key_len > 0)
	{
		if (idx + key_len >= inputLen)
			return "invalid key len";

		p->keyLen = key_len;
		memcpy(p->key, input + idx, key_len);

		idx += key_len;
	}

	const u_short value_len = ntohs((u_short)*(const unsigned short*)(input + idx));
	idx += sizeof(value_len);
	if (value_len > 0)
	{
		if (idx + value_len >= inputLen)
			return "invalid value len";

		p->valueLen = value_len;
		memcpy(p->value, input + idx, value_len);

		idx += value_len;
	}

	if (idx != inputLen - 4)
		return "invalid packet format";

	return NULL;
}

// FORNOW - Move where needed
// Cloned from smasher MurmurHash2.  More info: https://en.wikipedia.org/wiki/MurmurHash
unsigned long HashBytes(const unsigned char* data, unsigned long dataLen) {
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
