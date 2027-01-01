#include "pch.h"
#include "CacheServer.h"
#include "PacketCache.h"

bool PacketCacheServer(unsigned short port, size_t capacity) {	// create the UDP socket
#ifdef _DEBUG
	printf("Server startup...\nsocket...\n");
#endif
	SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock == INVALID_SOCKET)
	{
		int last_error = WSAGetLastError();
		printf("socket: %d\n", last_error);
		return false;
	}
#ifdef _DEBUG
	printf("bind...\n");
#endif
	struct sockaddr_in servaddr;
	memset(&servaddr, 0, sizeof(servaddr));
	servaddr.sin_family = AF_INET;
	servaddr.sin_addr.s_addr = INADDR_ANY;
	servaddr.sin_port = htons(port);
	if (bind(sock, (const struct sockaddr*)&servaddr, sizeof(servaddr)) != 0)
	{
		int last_error = WSAGetLastError();
		printf("bind: %d\n", last_error);
		return false;
	}

	PacketCache packet_cache;
	PacketCache_Init(&packet_cache, capacity);

	unsigned char input_buffer[PACKETCACHE_MAX_PACKET_SIZE];
	unsigned char output_buffer[PACKETCACHE_MAX_PACKET_SIZE];

	PacketCachePacket input_packet;
	CachePacket_Init(&input_packet);

	PacketCachePacket output_packet;
	CachePacket_Init(&output_packet);

	struct sockaddr_in clientaddr;
	struct sockaddr* clientaddr_addr = (struct sockaddr*)&clientaddr;
	memset(clientaddr_addr, 0, sizeof(clientaddr));

	int addr_len = 0;
	size_t output_len = 0;

	int max_packet_size = PACKETCACHE_MAX_PACKET_SIZE;

#ifdef _DEBUG
	char debug_packet_str[PACKETCACHE_MAX_PACKET_SIZE * 3];
#endif

	while (true)
	{
		// read the request
#ifdef _DEBUG
		printf("recvfrom...\n");
#endif
		addr_len = sizeof(clientaddr);
		int read_amount = recvfrom(sock, (char*)input_buffer, max_packet_size, 0, clientaddr_addr, &addr_len);
		if (read_amount <= 0)
		{
			int last_error = WSAGetLastError();
			printf("recvfrom: %d\n", last_error);
			continue;
		}

		// parse the input buffer into a usable packet
		bool success = true;
		if (success)
		{
			const char* parse_result = CachePacket_Parse(input_buffer, read_amount, &input_packet);
			if (parse_result != NULL)
			{
				printf("parse: %s\n", parse_result);
				output_packet.op = PCOP_Failure;
				success = false;
			}
#ifdef _DEBUG
			CachePacket_ToString(&input_packet, debug_packet_str, sizeof(debug_packet_str));
			printf("input: %s\n", debug_packet_str);
#endif
		}

		// process the packet
		if (success)
		{
#ifdef _DEBUG
			printf("process...\n");
#endif
			PacketCacheResult handle_result = PacketCache_HandleInput(&packet_cache, &input_packet, &output_packet);
			if (handle_result != PCR_Success)
			{
#ifdef _DEBUG
				printf("handle_packet: %d\n", (int)PCR_Success);
#endif
				output_packet.op = PCOP_Failure;
				success = false;
			}
#ifdef _DEBUG
			CachePacket_ToString(&output_packet, debug_packet_str, sizeof(debug_packet_str));
			printf("output: %s\n", debug_packet_str);
#endif
		}

		// pack the response into the output buffer
		const char* pack_result = CachePacket_Pack(&output_packet, output_buffer, &output_len);
		if (pack_result != NULL)
		{
			printf("pack: %s\n", pack_result);
			output_packet.op = PCOP_Failure;
		}

		// send the response
#ifdef _DEBUG
		printf("sendto...\n");
#endif
		if (sendto(sock, (const char*)output_buffer, (int)output_len, 0, clientaddr_addr, addr_len) < 0)
		{
			int last_error = WSAGetLastError();
			printf("sendto: %d\n", last_error);
			continue;
		}
	}
}
