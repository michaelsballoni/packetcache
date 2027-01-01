#include "pch.h"
#include "CachePacket.h"

#include "zlib.h"

unsigned long CrcBytes(const unsigned char* data, unsigned long dataLen) {
	unsigned int crc = crc32(0L, Z_NULL, 0);
	return crc32(crc, data, dataLen);
}

const char* CachePacket_Pack(PacketCachePacket* p, unsigned char* output, size_t* pOutputLen) {
	*pOutputLen = 0;
	size_t output_len = 0;
	if ((PACKETCACHE_MIN_PACKET_SIZE + p->keyLen + p->valueLen) > PACKETCACHE_MAX_PACKET_SIZE)
		return "too much data";

	output[output_len++] = (unsigned char)p->op;

	unsigned long ttl_net = htonl((unsigned long)p->expiration);
	unsigned char* ttl_data = (unsigned char*)&ttl_net;
	output[output_len++] = ttl_data[0];
	output[output_len++] = ttl_data[1];
	output[output_len++] = ttl_data[2];
	output[output_len++] = ttl_data[3];

	unsigned short key_len_net = htons((unsigned short)p->keyLen);
	unsigned char* key_len_data = (unsigned char*)&key_len_net;
	output[output_len++] = key_len_data[0];
	output[output_len++] = key_len_data[1];
	memcpy(output + output_len, p->key, p->keyLen);
	output_len += p->keyLen;

	unsigned short value_len_net = htons((unsigned short)p->valueLen);
	unsigned char* value_len_data = (unsigned char*)&value_len_net;
	output[output_len++] = value_len_data[0];
	output[output_len++] = value_len_data[1];
	memcpy(output + output_len, p->value, p->valueLen);
	output_len += p->valueLen;

	const unsigned long crc_value = CrcBytes(output, (unsigned long)output_len);
	const unsigned long crc_net = htonl(crc_value);
	const unsigned char* crc_data = (unsigned char*)&crc_net;
	output[output_len++] = crc_data[0];
	output[output_len++] = crc_data[1];
	output[output_len++] = crc_data[2];
	output[output_len++] = crc_data[3];

	*pOutputLen = output_len;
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
	p->expiration = ttl;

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

PacketCacheResult CachePacket_SelfTest(void) {
#ifdef _DEBUG
	printf("CachePacket_SelfTest...\n");
	PacketCachePacket input = { 0 };
	input.op = PCOP_Put;
	input.expiration = 100;
	input.keyLen = 6;
	memcpy(input.key, "foobar", input.keyLen);	
	input.valueLen = 4;
	memcpy(input.value, "fred", input.valueLen);

	char input_str[PACKETCACHE_MAX_PACKET_SIZE * 4] = { 0 };
	CachePacket_ToString(&input, input_str, sizeof(input_str));
	printf("input1: %s\n", input_str);

	printf("pack\n");
	size_t input_buffer_len = 0;
	unsigned char input_buffer[PACKETCACHE_MAX_PACKET_SIZE] = { 0 };
	const char* pack_err = CachePacket_Pack(&input, input_buffer, &input_buffer_len);
	if (pack_err != NULL) {
		printf("pack_err: %s\n", pack_err);
		return PCR_AssertionFailure;
	}

	printf("parse\n");
	PacketCachePacket output = { 0 };
	const char* parse_err = CachePacket_Parse(input_buffer, input_buffer_len, &output);
	if (parse_err != NULL) {
		printf("parse_err: %s\n", parse_err);
		return PCR_AssertionFailure;
	}

	char output_str[PACKETCACHE_MAX_PACKET_SIZE * 4] = { 0 };
	CachePacket_ToString(&output, output_str, sizeof(output_str));
	printf("output: %s\n", output_str);

	printf("pack\n");
	size_t input_buffer_len2 = 0;
	unsigned char input_buffer2[PACKETCACHE_MAX_PACKET_SIZE] = { 0 };
	const char* pack_err2 = CachePacket_Pack(&output, input_buffer2, &input_buffer_len2);
	if (pack_err2 != NULL) {
		printf("pack_err2: %s\n", pack_err2);
		return PCR_AssertionFailure;
	}

	printf("parse\n");
	PacketCachePacket input2 = { 0 };
	const char* parse_err2 = CachePacket_Parse(input_buffer2, input_buffer_len2, &input2);
	if (parse_err2 != NULL) {
		printf("parse_err2: %s\n", parse_err2);
		return PCR_AssertionFailure;
	}

	char input_str2[PACKETCACHE_MAX_PACKET_SIZE * 4] = { 0 };
	CachePacket_ToString(&input2, input_str2, sizeof(input_str2));
	printf("input2: %s\n", input_str2);

	if (strcmp(input_str, input_str2) != 0) {
		printf("strings differ\n");
		return PCR_AssertionFailure;
	}

	printf("...CachePacket_SelfTest completes\n");
#endif
	return PCR_Success;
}