/*
 * <winsock.h> for the port: types, constants and declarations only, so that shared headers (CODE/TCPIP.H,
 * WSPROTO.H ...) compile. The network code itself is left out (src/build/omit.txt); none of these functions
 * is implemented or called on the board.
 */
#pragma once
#include "windows.h"

typedef unsigned int SOCKET;
typedef unsigned long u_long;
typedef unsigned short u_short;
typedef unsigned char u_char;
#define INVALID_SOCKET ((SOCKET)(~0))
#define SOCKET_ERROR (-1)
#define MAXGETHOSTSTRUCT 1024
#define INADDR_ANY 0x00000000UL
#define INADDR_NONE 0xffffffffUL
#define AF_INET 2
#define AF_IPX 6
#define AF_NS 6
#define SOCK_STREAM 1
#define SOCK_DGRAM 2
#define IPPROTO_TCP 6
#define IPPROTO_UDP 17
#define SOL_SOCKET 0xffff
#define SO_BROADCAST 0x0020
#define SO_LINGER 0x0080
#define SO_SNDBUF 0x1001
#define SO_RCVBUF 0x1002
#define SO_ERROR 0x1007
#define FD_READ 0x01
#define FD_WRITE 0x02
#define FD_ACCEPT 0x08
#define FD_CONNECT 0x10
#define FD_CLOSE 0x20
#define WSABASEERR 10000
#define WSAEWOULDBLOCK (WSABASEERR + 35)
#define WSAECONNRESET (WSABASEERR + 54)
#define WSAGETSELECTEVENT(lParam) LOWORD(lParam)
#define WSAGETSELECTERROR(lParam) HIWORD(lParam)
#define WSAGETASYNCERROR(lParam) HIWORD(lParam)
#define WSADESCRIPTION_LEN 256
#define WSASYS_STATUS_LEN 128

struct in_addr {
	union {
		struct { u_char s_b1, s_b2, s_b3, s_b4; } S_un_b;
		struct { u_short s_w1, s_w2; } S_un_w;
		u_long S_addr;
	} S_un;
};
#define s_addr S_un.S_addr
typedef struct in_addr IN_ADDR, *PIN_ADDR, *LPIN_ADDR;
struct sockaddr { u_short sa_family; char sa_data[14]; };
typedef struct sockaddr SOCKADDR, *PSOCKADDR, *LPSOCKADDR;
struct sockaddr_in { short sin_family; u_short sin_port; struct in_addr sin_addr; char sin_zero[8]; };
typedef struct sockaddr_in SOCKADDR_IN, *PSOCKADDR_IN, *LPSOCKADDR_IN;
struct hostent { char *h_name; char **h_aliases; short h_addrtype; short h_length; char **h_addr_list; };
#define h_addr h_addr_list[0]
typedef struct hostent HOSTENT, *PHOSTENT, *LPHOSTENT;
struct linger { u_short l_onoff; u_short l_linger; };
typedef struct WSAData {
	WORD wVersion; WORD wHighVersion;
	char szDescription[WSADESCRIPTION_LEN + 1]; char szSystemStatus[WSASYS_STATUS_LEN + 1];
	unsigned short iMaxSockets; unsigned short iMaxUdpDg; char *lpVendorInfo;
} WSADATA, *LPWSADATA;

u_long htonl(u_long); u_short htons(u_short); u_long ntohl(u_long); u_short ntohs(u_short);
unsigned long inet_addr(const char *); char *inet_ntoa(struct in_addr);
int gethostname(char *, int);
SOCKET socket(int, int, int); int closesocket(SOCKET); int bind(SOCKET, const struct sockaddr *, int);
int connect(SOCKET, const struct sockaddr *, int); int listen(SOCKET, int);
SOCKET accept(SOCKET, struct sockaddr *, int *);
int send(SOCKET, const char *, int, int); int recv(SOCKET, char *, int, int);
int sendto(SOCKET, const char *, int, int, const struct sockaddr *, int);
int recvfrom(SOCKET, char *, int, int, struct sockaddr *, int *);
int setsockopt(SOCKET, int, int, const char *, int); int getsockopt(SOCKET, int, int, char *, int *);
int ioctlsocket(SOCKET, long, u_long *);
int WSAStartup(WORD, LPWSADATA); int WSACleanup(void); int WSAGetLastError(void);
int WSAAsyncSelect(SOCKET, HWND, unsigned int, long);
HANDLE WSAAsyncGetHostByName(HWND, unsigned int, const char *, char *, int);
HANDLE WSAAsyncGetHostByAddr(HWND, unsigned int, const char *, int, int, char *, int);
int WSACancelAsyncRequest(HANDLE);
