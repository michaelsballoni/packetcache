#include "pch.h"
#include "Cache.h"

int main(int arc, char* argv[])
{
    if (arc <= 1) {
        printf("Usage: packetcache -t | -c <host> <port> | -s <port>\n");
        printf("-t - Run unit tests\n");
        printf("-c - Run client to connect to server and interact\n");
        printf("-s - Run server to host the protocol on a port\n");
        return 0;
    }

    if (strcmp(argv[0], "-c")) {
        // FORNOW - Unpack host and port
        //          Connect to server
        //          Interact with server: get, set, rem, clr
        return 0;
    }

    if (strcmp(argv[0], "-s")) {
        // FORNOW - Unpack host and port
        //          Interact with clients
        return 0;
    }
}
