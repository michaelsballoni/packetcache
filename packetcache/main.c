#include "pch.h"
#include "CacheServer.h"
#include "PacketCache.h"

int main(int argc, char* argv[]) {
#ifdef _WIN32
    WSADATA wsaData;
    int wsa_error = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (wsa_error != 0) {
        printf("Setting up Windows networking failed: %d\n", wsa_error);
        return 1;
    }
#endif
    PacketCacheResult test_result = PacketCache_SelfTest();
    if (test_result != PCR_Success) {
        printf("Initialization test failed: %d\n", (int)test_result);
        return 1;
    }

    if (argc != 3) {
        printf("Usage: packetcache: <port> <capacity>\n");
        return 0;
    }

    unsigned short port = 0;
    if (sscanf(argv[1], "%hu", &port) != 1 || port == 0) {
        printf("Invalid server port number; only port numbers 1-65536 allowed\n");
        return 1;
    }

    size_t capacity = 0;
    if (sscanf(argv[2], "%zu", &capacity) != 1 || capacity == 0) {
        printf("Invalid capacity; must be > 0\n");
        return 1;
    }

    PacketCacheResult result = PacketCacheServer(port, capacity);
    return result == PCR_Success ? 0 : 1;
}
