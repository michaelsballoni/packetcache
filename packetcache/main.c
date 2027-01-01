#include "pch.h"
#include "CacheServer.h"
#include "PacketCache.h"

int main(int argc, char* argv[]) {
    PacketCacheResult test_result = PacketCache_SelfTest();
    if (test_result != PCR_Success) {
        printf("Initialization test failed: %d\n", (int)test_result);
        return 1;
    }

    if (argc <= 1) {
        printf("Usage: packetcache: -c <host> <port> | -s <port> <capacity>\n");
        printf("-c - Run client to connect to server and interact\n");
        printf("-s - Run server to host the protocol on a port\n");
        return 0;
    }

    if (strcmp(argv[1], "-c")) {
        // FORNOW - Unpack host and port
        //          Connect to server
        //          Interact with server: get, set, rem, clr
        return 0;
    }

    if (strcmp(argv[1], "-s")) {
        if (argc < 4) {
            printf("Not enough parameters for -s serving; supply port number to listen on and capacity\n");
            return 1;
        }

        unsigned short port = 0;
        if (sscanf_s(argv[2], "%hu", &port) != 1 || port == 0)
        if (argc < 3) {
            printf("Invalid port number for -s serving; only port numbers 1-65536 allowed\n");
            return 1;
        }

        size_t capacity = 0;
        if (sscanf_s(argv[3], "%zu", &capacity) != 1 || capacity == 0) {
            printf("Invalid capacity, must be > 0\n");
            return 1;
        }

        PacketCacheResult result = PacketCacheServer(port, capacity);
        return result == PCR_Success ? 0 : 1;
    }
}
