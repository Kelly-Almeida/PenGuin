#ifndef IPA 
#define IPA
// Referência:
// https://www.geeksforgeeks.org/c/c-program-display-hostname-ip-address/
// compatibilização com o windows feita com a ajuda do Claude Code.
// C program to display hostname
// and IP address

#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
  #include <winsock2.h>
  #pragma comment(lib, "ws2_32.lib")   /* MSVC; for MinGW add -lws2_32 */
  #define NET_ERR() WSAGetLastError()
#else
  #include <unistd.h>
  #include <errno.h>
  #include <netdb.h>
  #include <arpa/inet.h>
  #define NET_ERR() errno
#endif

// Função criada pelo Claude code.
static void die(const char *what);

int get_host_ip(char *ip);

#endif
