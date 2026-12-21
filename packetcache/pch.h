#ifndef PCH_H
#define PCH_H

#ifdef _WIN32_WINNT
#include <winsock2.h>
#include <windows.h>

#pragma comment(lib, "Ws2_32.lib")
#endif

#include <stdbool.h>
#include <memory.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#endif // PCH_H