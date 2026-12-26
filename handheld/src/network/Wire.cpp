#include "Wire.h"
#include <cstring>
#include <cstdio>
#ifdef NXDK
#include <lwip/opt.h>
#undef LWIP_COMPAT_SOCKETS
#define LWIP_COMPAT_SOCKETS 0
#include <lwip/sockets.h>
#include <lwip/netif.h>
#include <lwip/netifapi.h>
#include <lwip/dhcp.h>
#include <nxdk/net.h>
#include <nxdk/configsector.h>
#include <windows.h>
#define SYS(f) lwip_##f
extern "C" struct netif* g_pnetif;
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#define SYS(f) ::f
#endif

namespace Wire {

static volatile int s_state = OFF;

#ifdef NXDK
/// As the dashboard has it, or by DHCP. Two consoles on one cable have nobody to ask: they make up an address of their own
static DWORD WINAPI bringUp(LPVOID) {
	nxdk_network_config_sector_t saved;
	nx_net_parameters_t ask; // a console that was never set up for a network has nothing saved
	memset(&ask, 0, sizeof(ask));
	ask.ipv4_mode = NX_NET_DHCP;
	const int r = nxNetInit(nxLoadNetworkConfig(&saved) ? NULL : &ask);
	if (r == -2 && g_pnetif) {
		ip4_addr_t ip, mask, gate;
		const unsigned char* mac = g_pnetif->hwaddr;
		IP4_ADDR(&ip, 169, 254, 1 + mac[4] % 253, 1 + mac[5] % 253);
		IP4_ADDR(&mask, 255, 255, 0, 0);
		IP4_ADDR(&gate, 0, 0, 0, 0);
		netifapi_dhcp_release_and_stop(g_pnetif);
		netifapi_netif_set_addr(g_pnetif, &ip, &mask, &gate);
		netifapi_netif_set_up(g_pnetif);
		s_state = READY;
	} else s_state = r == 0 ? READY : NO_CABLE;
	return 0;
}
#endif

void start() {
	if (s_state != OFF) return;
	#ifdef NXDK
	s_state = STARTING;
	HANDLE h = CreateThread(NULL, 0, bringUp, NULL, 0, NULL);
	if (h) CloseHandle(h); else s_state = NO_CABLE;
	#else
	s_state = READY;
	#endif
}
State state() { return (State)s_state; }

static void patient(int s) {
	#ifdef NXDK
	int on = 1;
	lwip_ioctl(s, FIONBIO, &on);
	#else
	fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
	#endif
}
static bool busy() {
	#ifdef NXDK
	return errno == EWOULDBLOCK || errno == EAGAIN || errno == EINPROGRESS;
	#else
	return errno == EWOULDBLOCK || errno == EAGAIN || errno == EINPROGRESS || errno == EINTR;
	#endif
}
static void quick(int s) { int on = 1; SYS(setsockopt)(s, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on)); }
static sockaddr_in at(unsigned address, int port) {
	sockaddr_in a;
	memset(&a, 0, sizeof(a));
	a.sin_family = AF_INET; a.sin_port = htons((unsigned short)port); a.sin_addr.s_addr = address;
	return a;
}

int listen(int port) {
	const int s = SYS(socket)(AF_INET, SOCK_STREAM, 0);
	if (s < 0) return -1;
	int on = 1;
	SYS(setsockopt)(s, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
	sockaddr_in a = at(0, port);
	if (SYS(bind)(s, (sockaddr*)&a, sizeof(a)) < 0 || SYS(listen)(s, 4) < 0) { SYS(close)(s); return -1; }
	patient(s);
	return s;
}

int accept(int from) {
	sockaddr_in a; socklen_t n = sizeof(a);
	const int s = SYS(accept)(from, (sockaddr*)&a, &n);
	if (s < 0) return -1;
	patient(s); quick(s);
	return s;
}

int call(unsigned address, int port) {
	const int s = SYS(socket)(AF_INET, SOCK_STREAM, 0);
	if (s < 0) return -1;
	patient(s); quick(s);
	sockaddr_in a = at(address, port);
	if (SYS(connect)(s, (sockaddr*)&a, sizeof(a)) < 0 && !busy()) { SYS(close)(s); return -1; }
	return s;
}

int through(int s) {
	fd_set w; FD_ZERO(&w); FD_SET(s, &w);
	timeval none = { 0, 0 };
	if (SYS(select)(s + 1, NULL, &w, NULL, &none) <= 0) return 0;
	int e = 0; socklen_t n = sizeof(e);
	SYS(getsockopt)(s, SOL_SOCKET, SO_ERROR, &e, &n);
	return e ? -1 : 1;
}

int send(int s, const char* data, int n) {
	#ifdef NXDK
	const int r = lwip_send(s, data, n, 0);
	#else
	const int r = ::send(s, data, n, MSG_NOSIGNAL);
	#endif
	return r >= 0 ? r : busy() ? 0 : -1;
}

int receive(int s, char* data, int n) {
	const int r = SYS(recv)(s, data, n, 0);
	return r > 0 ? r : r == 0 ? -1 : busy() ? 0 : -1;
}

void close(int s) { if (s >= 0) SYS(close)(s); }

int horn(int port) {
	const int s = SYS(socket)(AF_INET, SOCK_DGRAM, 0);
	if (s < 0) return -1;
	int on = 1;
	SYS(setsockopt)(s, SOL_SOCKET, SO_BROADCAST, &on, sizeof(on));
	SYS(setsockopt)(s, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
	sockaddr_in a = at(0, port);
	if (port && SYS(bind)(s, (sockaddr*)&a, sizeof(a)) < 0) { SYS(close)(s); return -1; }
	patient(s);
	return s;
}

void shout(int s, int port, const char* data, int n) {
	sockaddr_in a = at(0xffffffffu, port);
	SYS(sendto)(s, data, n, 0, (sockaddr*)&a, sizeof(a));
	#ifndef NXDK
	a = at(htonl(0x7f000001), port); // another copy on this machine
	SYS(sendto)(s, data, n, 0, (sockaddr*)&a, sizeof(a));
	#endif
}

int hear(int s, char* data, int n, unsigned& address) {
	sockaddr_in a; socklen_t l = sizeof(a);
	const int r = SYS(recvfrom)(s, data, n, 0, (sockaddr*)&a, &l);
	if (r <= 0) return 0;
	address = a.sin_addr.s_addr;
	return r;
}

unsigned addressOf(const char* t) {
	unsigned a[4] = { 0, 0, 0, 0 };
	if (sscanf(t, "%u.%u.%u.%u", a, a + 1, a + 2, a + 3) != 4) return 0;
	return a[0] | a[1] << 8 | a[2] << 16 | a[3] << 24;
}
std::string textOf(unsigned a) { char s[20]; sprintf(s, "%u.%u.%u.%u", a & 255, a >> 8 & 255, a >> 16 & 255, a >> 24); return s; }

}
