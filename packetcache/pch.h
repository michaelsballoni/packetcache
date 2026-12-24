#ifndef PCH_H
#define PCH_H

#pragma warning(disable : 4820)
#pragma warning(disable : 4668)
#pragma warning(disable : 5045)

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#pragma comment(lib, "Ws2_32.lib")
#endif

#include <stdbool.h>
#include <memory.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#endif // PCH_H