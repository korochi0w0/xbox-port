#ifndef XBOX_WINSOCK2_SHIM_H__
#define XBOX_WINSOCK2_SHIM_H__
// Just enough for RakNet's address types to compile. No sockets are opened.
#include <windows.h>
#include <stdint.h>
// kernel thread priorities, also the names of RakNet enum values
#undef HIGH_PRIORITY
#undef LOW_PRIORITY
#undef min
#undef max
#ifndef AF_INET
#define AF_INET 2
#define SOCK_DGRAM 2
#define IPPROTO_IP 0
#endif
typedef unsigned int SOCKET;
#define INVALID_SOCKET (SOCKET)(~0)
struct in_addr { union { struct { uint8_t s_b1, s_b2, s_b3, s_b4; } S_un_b; uint32_t s_addr; } S_un; };
#define s_addr S_un.s_addr
struct sockaddr { uint16_t sa_family; char sa_data[14]; };
struct sockaddr_in { int16_t sin_family; uint16_t sin_port; struct in_addr sin_addr; char sin_zero[8]; };
static inline uint16_t htons(uint16_t v) { return (uint16_t)((v << 8) | (v >> 8)); }
static inline uint16_t ntohs(uint16_t v) { return htons(v); }
static inline uint32_t htonl(uint32_t v) { return __builtin_bswap32(v); }
static inline uint32_t ntohl(uint32_t v) { return __builtin_bswap32(v); }
static inline uint32_t inet_addr(const char*) { return 0x0100007f; }
static inline char* inet_ntoa(struct in_addr) { static char s[] = "127.0.0.1"; return s; }
#endif
