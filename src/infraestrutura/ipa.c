// Referência:
// https://www.geeksforgeeks.org/c/c-program-display-hostname-ip-address/
// compatibilização com o windows feita com a ajuda do Claude Code.
// C program to display hostname
// and IP address

#include "ipa.h"

// Função criada pelo Claude code.
static void die(const char *what){

    fprintf(stderr, "%s failed (error %d)\n", what, NET_ERR());
#ifdef _WIN32
    WSACleanup();
#endif
    exit(1);
}

int get_host_ip(char *ip){

#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "WSAStartup failed\n");
        return 1;
    }
#endif

    char hostbuffer[256];
    if (gethostname(hostbuffer, sizeof hostbuffer) != 0)
        die("gethostname");

    struct hostent *host_entry = gethostbyname(hostbuffer);
    if (host_entry == NULL)
        die("gethostbyname");

    //char *ip = inet_ntoa(*(struct in_addr *)host_entry->h_addr_list[0]);
    ip = inet_ntoa(*(struct in_addr *)host_entry->h_addr_list[0]);

    //printf("Hostname: %s\n", hostbuffer);
    printf("Host IP: %s\n", ip);

#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}

