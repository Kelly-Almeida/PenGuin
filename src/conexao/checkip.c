/*
 * Obtém o IP privado (IPv4) do computador e grava em um buffer.
 *
 * Prioridade: 1) cabo (Ethernet)   2) Wi-Fi
 * Assim, se o cabo estiver conectado usamos ele; se não, usamos o Wi-Fi.
 *
 * Compilar:
 *   Linux:           gcc ip_privado.c -o ip_privado
 *   Windows (MSVC):  cl ip_privado.c        (as libs são linkadas via #pragma)
 *   Windows (MinGW): gcc ip_privado.c -o ip_privado.exe -liphlpapi -lws2_32
 */

#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600 /* Vista+: necessário para inet_ntop */
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <stdlib.h>
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")
#else
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#endif

#include <stdio.h>
#include <string.h>
#include "checkip.h"

/* Tipos de interface, em ordem de preferência (menor = melhor) */
#define TIPO_NENHUM   0
#define TIPO_ETHERNET 1
#define TIPO_WIFI     2

/* 169.254.x.x é o endereço que o sistema inventa quando não conseguiu IP do roteador
 * (sem DHCP). Ninguém consegue se conectar nele, então ignoramos. */
static int eh_link_local(const struct in_addr *endereco) {
    unsigned long ip = ntohl(endereco->s_addr);
    return (ip >> 16) == ((169u << 8) | 254u);
}

#ifdef _WIN32
/* ===================== Windows ===================== */

static int tipo_interface(const IP_ADAPTER_ADDRESSES *a) {
    if (a->IfType == IF_TYPE_ETHERNET_CSMACD) return TIPO_ETHERNET;
    if (a->IfType == IF_TYPE_IEEE80211)       return TIPO_WIFI;
    return TIPO_NENHUM;
}

int obter_ip_rede(char* buf, size_t tamanho) {
    ULONG tam_lista = 15000; /* tamanho inicial recomendado pela Microsoft */
    IP_ADAPTER_ADDRESSES* adaptadores = NULL;
    ULONG ret;
    int tentativas = 0;
    int melhor = TIPO_NENHUM; /* tipo do melhor IP encontrado até agora */
    ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;

    if (buf == NULL || tamanho < INET_ADDRSTRLEN) return -1;
    buf[0] = '\0';

    /* O buffer pode ser pequeno demais: a API devolve o tamanho certo e tentamos de novo */
    do {
        adaptadores = (IP_ADAPTER_ADDRESSES*)malloc(tam_lista);
        if (adaptadores == NULL) return -1;
        ret = GetAdaptersAddresses(AF_INET, flags, NULL, adaptadores, &tam_lista);
        if (ret == ERROR_BUFFER_OVERFLOW) {
            free(adaptadores);
            adaptadores = NULL;
        }
    } while (ret == ERROR_BUFFER_OVERFLOW && ++tentativas < 3);

    if (ret != NO_ERROR) {
        free(adaptadores);
        return -1;
    }

    for (IP_ADAPTER_ADDRESSES* a = adaptadores; a != NULL; a = a->Next) {
        if (a->OperStatus != IfOperStatusUp) continue;   /* só interfaces conectadas */

        int tipo = tipo_interface(a);
        if (tipo == TIPO_NENHUM) continue;
        if (melhor != TIPO_NENHUM && tipo >= melhor) continue; /* já temos um igual ou melhor */

        for (IP_ADAPTER_UNICAST_ADDRESS* u = a->FirstUnicastAddress; u != NULL; u = u->Next) {
            struct sockaddr_in* pAddr = (struct sockaddr_in*)u->Address.lpSockaddr;
            if (eh_link_local(&pAddr->sin_addr)) continue;
            if (inet_ntop(AF_INET, &pAddr->sin_addr, buf, tamanho) != NULL) {
                melhor = tipo;
                break;
            }
        }
    }

    free(adaptadores);
    return melhor == TIPO_NENHUM ? -1 : 0;
}

#else
/* ===================== Linux / Unix ===================== */

/* Descobre o tipo pelo nome da interface:
 *   en  -> enp3s0, eno1, ens33 (Ethernet, nomes do systemd)
 *   eth -> eth0                (Ethernet, esquema antigo)
 *   wl  -> wlo1, wlp2s0, wlan0 (Wi-Fi) */
static int tipo_interface(const char* nome) {
    if (strncmp(nome, "en", 2) == 0 || strncmp(nome, "eth", 3) == 0) return TIPO_ETHERNET;
    if (strncmp(nome, "wl", 2) == 0) return TIPO_WIFI;
    return TIPO_NENHUM;
}

int obter_ip_rede(char* buf, size_t tamanho) {
    struct ifaddrs* ifaddr, * ifa;
    int melhor = TIPO_NENHUM; /* tipo do melhor IP encontrado até agora */

    if (buf == NULL || tamanho < INET_ADDRSTRLEN) return -1;
    buf[0] = '\0';

    if (getifaddrs(&ifaddr) == -1) return -1;

    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == NULL) continue;
        if (ifa->ifa_addr->sa_family != AF_INET) continue;
        /* só interfaces ligadas e conectadas (cabo plugado / Wi-Fi associado) */
        if (!(ifa->ifa_flags & IFF_UP) || !(ifa->ifa_flags & IFF_RUNNING)) continue;

        int tipo = tipo_interface(ifa->ifa_name);
        if (tipo == TIPO_NENHUM) continue;
        if (melhor != TIPO_NENHUM && tipo >= melhor) continue; /* já temos um igual ou melhor */

        struct sockaddr_in* pAddr = (struct sockaddr_in*)ifa->ifa_addr;
        if (eh_link_local(&pAddr->sin_addr)) continue;
        if (inet_ntop(AF_INET, &pAddr->sin_addr, buf, (socklen_t)tamanho) != NULL) {
            melhor = tipo;
        }
    }

    freeifaddrs(ifaddr);
    return melhor == TIPO_NENHUM ? -1 : 0;
}
#endif
