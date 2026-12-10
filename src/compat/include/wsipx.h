/* <wsipx.h> for the port: the IPX address type only (network code is left out, see src/build/omit.txt). */
#pragma once
#include "winsock.h"
typedef struct sockaddr_ipx { short sa_family; char sa_netnum[4]; char sa_nodenum[6]; unsigned short sa_socket; }
	SOCKADDR_IPX, *PSOCKADDR_IPX, *LPSOCKADDR_IPX;
#define NSPROTO_IPX 1000
