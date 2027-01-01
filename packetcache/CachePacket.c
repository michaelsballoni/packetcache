#include "pch.h"
#include "CachePacket.h"

#include "zlib.h"

unsigned long CrcBytes(const unsigned char* data, unsigned long dataLen) {
	unsigned int crc = crc32(0L, Z_NULL, 0);
	return crc32(crc, data, dataLen);
}

const char* CachePacket_Pack(PacketCachePacket* p, unsigned char* output, size_t* outputLen) {
	*outputLen = 0;

	if ((PACKETCACHE_MIN_PACKET_SIZE + p->keyLen + p->valueLen) > PACKETCACHE_MAX_PACKET_SIZE)
		return "too much data";

	output[*outputLen++] = (unsigned char)p->op;

	unsigned long ttl_net = htonl((unsigned long)p->expiration);
	unsigned char* ttl_data = (unsigned char*)&ttl_net;
	memcpy(output, ttl_data, sizeof(ttl_net));
	outputLen += sizeof(ttl_net);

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
	memcpy(output, crc_data, sizeof(crc_net));
	outputLen += sizeof(crc_net);

	return NULL;
}

const char* CachePacket_Parse(const unsigned char* input, size_t inputLen, PacketCachePacket* p) {
	CachePacket_Init(p);

	if (inputLen < PACKETCACHE_MIN_PACKET_SIZE)
		return "too small";
	else if (inputLen > PACKETCACHE_MAX_PACKET_SIZE)
		return "too big";

	const unsigned long crc_computed = CrcBytes(input, (unsigned char)inputLen - sizeof(unsigned long));
	const unsigned long crc_given = ntohl((unsigned long)*(const unsigned long*)(input + inputLen - sizeof(unsigned long)));
	if (crc_given != crc_computed)
		return "checksum mismatch";

	size_t idx = 0;
	p->op = (PacketCacheOp)input[idx++];

	const unsigned long ttl = ntohl((unsigned long)*(const unsigned long*)(input + idx));
	idx += sizeof(ttl);
	p->expiration = time(NULL) + ttl;

	const unsigned short key_len = ntohs((unsigned long)*(const unsigned short*)(input + idx));
	idx += sizeof(key_len);
	if (key_len > 0)
	{
		if (idx + key_len >= inputLen)
			return "invalid key len";

		p->keyLen = key_len;
		memcpy(p->key, input + idx, key_len);

		idx += key_len;
	}

	const unsigned short value_len = ntohs((unsigned short)*(const unsigned short*)(input + idx));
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

void CachePacket_ToString(PacketCachePacket* p, char* output, size_t bufferLen) {
	char key_str[PACKETCACHE_MAX_PACKET_SIZE + 1] = { 0 };
	memcpy((unsigned char*)key_str, p->key, p->keyLen);

	char val_str[PACKETCACHE_MAX_PACKET_SIZE + 1] = { 0 };
	memcpy((unsigned char*)val_str, p->value, p->valueLen);

	sprintf_s
	(
		output, bufferLen, 
		"op: %d - ttl: %d - key: %s - value: %s", 
		(int)p->op, (int)p->expiration, key_str, val_str
	);
}
