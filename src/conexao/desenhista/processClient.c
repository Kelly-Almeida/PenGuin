#include "processClient.h"

#include <ctype.h>
#include <string.h>
#include <stdio.h>

#if defined(_WIN32) || defined(WIN32)
    #define strcasecmp _stricmp
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #define CLOSE_SOCKET(s) closesocket(s)
    #define SEND_FLAGS 0
#else
    #include <unistd.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <signal.h>
    #define CLOSE_SOCKET(s) close(s)
    #ifndef MSG_NOSIGNAL
        #define MSG_NOSIGNAL 0
    #endif
    #define SEND_FLAGS MSG_NOSIGNAL
#endif

#include <allegro5/threads.h>

#define PORT 5000

void trim(char *str) {
    if (str == NULL) return;

    char *inicio = str;
    while (isspace((unsigned char)*inicio)) inicio++;

    if (*inicio == '\0'){*str = '\0'; return;}

    char *fim = inicio + strlen(inicio) - 1;
    while (fim > inicio && isspace((unsigned char)*fim)) fim--;

    size_t novo_tamanho = (size_t)(fim - inicio + 1);
    memmove(str, inicio, novo_tamanho);
    str[novo_tamanho] = '\0';
}

void *client(ALLEGRO_THREAD *thread, void *arg) {
    MSG_S *fila = (MSG_S *) arg;
    MSG_C *chat = fila->msg_c;

    #if !defined(_WIN32) && !defined(WIN32)
        signal(SIGPIPE, SIG_IGN);
    #else
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            printf("Erro ao inicializar Winsock\n");
            return NULL;
        }
    #endif

    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    while (!al_get_thread_should_stop(thread)) {
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) {
            printf("Erro na criacao do Socket\n");
            al_rest(0.2);
            continue;
        }

        if (inet_pton(AF_INET, fila->ip_servidor, &serv_addr.sin_addr) <= 0) {
            printf("Endereco invalido / nao suportado\n");
            CLOSE_SOCKET(sock);
            al_rest(0.2);
            continue;
        }

        #if defined(_WIN32) || defined(WIN32)
                u_long mode = 1;
                ioctlsocket(sock, FIONBIO, &mode);
        #else
                int flags = fcntl(sock, F_GETFL, 0);
                fcntl(sock, F_SETFL, flags | O_NONBLOCK);
        #endif

        if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            printf("Falha na conexao com o servidor\n");
            CLOSE_SOCKET(sock);
            al_rest(0.2);
            continue;
        }

        printf("Cliente conectado ao servidor!\n");

        char bf[] = "INIT";

        int env = send(sock, bf, (int)strlen(bf), SEND_FLAGS);
        if (env <= 0) {
            printf("Servidor encerrou a conexao! Finalizando thread do cliente.\n");
            break;
        }

        #if defined(_WIN32) || defined(WIN32)
            u_long mode = 1;
            ioctlsocket(sock, FIONBIO, &mode);
        #endif

        al_lock_mutex(chat->mutex);
        chat->contador = 0;
        chat->evento = false;
        chat->conexao = sock;
        chat->finalizar = false;
        chat->tent->acertou = false;
        chat->tent->povoado = false;
        chat->venceu = false;
        al_unlock_mutex(chat->mutex);

        ALLEGRO_THREAD *chatCliente = al_create_thread(chatClient, chat);
        al_start_thread(chatCliente);

        while (!al_get_thread_should_stop(thread)) {
            al_lock_mutex(chat->mutex);
            bool deveFinalizar = chat->finalizar;
            bool temTentativa = chat->tent->povoado;
            al_unlock_mutex(chat->mutex);

            if (deveFinalizar) break;

            al_lock_mutex(fila->mutex);
            while (!fila->evento && !al_get_thread_should_stop(thread) && !temTentativa && !deveFinalizar) {
                ALLEGRO_TIMEOUT timeout;
                al_init_timeout(&timeout, 0.05);
                al_wait_cond_until(fila->cond, fila->mutex, &timeout);

                al_lock_mutex(chat->mutex);
                deveFinalizar = chat->finalizar;
                temTentativa = chat->tent->povoado;
                al_unlock_mutex(chat->mutex);
            }

            char msg_env[256] = "";
            if (fila->evento) {
                strncpy(msg_env, fila->msg_in, sizeof(msg_env) - 1);
                msg_env[sizeof(msg_env) - 1] = '\0';
                fila->evento = false;
            }
            al_unlock_mutex(fila->mutex);

            al_lock_mutex(chat->mutex);
            temTentativa = chat->tent->povoado;
            bool acertouTent = chat->tent->acertou;
            if (temTentativa) chat->tent->povoado = false;
            al_unlock_mutex(chat->mutex);

            if (strlen(msg_env) > 0 || temTentativa) {
                char buffer_formatado[280];

                if (temTentativa) {
                    snprintf(buffer_formatado, sizeof(buffer_formatado), "TENT %d\n", acertouTent);
                } else {
                    snprintf(buffer_formatado, sizeof(buffer_formatado), "%s\n", msg_env);
                }

                int enviou = send(sock, buffer_formatado, (int)strlen(buffer_formatado), SEND_FLAGS);
                if (enviou <= 0) {
                    printf("Servidor encerrou a conexao! Finalizando thread do cliente.\n");
                    break;
                }
            }
        }

        al_set_thread_should_stop(chatCliente);
        al_join_thread(chatCliente, NULL);
        al_destroy_thread(chatCliente);
        CLOSE_SOCKET(sock);

        printf("Desconectado do servidor :P\n");
        al_lock_mutex(chat->mutex);
        bool saiuPorFim = chat->finalizar;
        al_unlock_mutex(chat->mutex);
        if (saiuPorFim) break;
    }

    #if defined(_WIN32) || defined(WIN32)
        WSACleanup();
    #endif

    return NULL;
}

void transpCliente(MSG_S *data, const char *msg) {
    al_lock_mutex(data->mutex);

    while (data->evento) {
        al_unlock_mutex(data->mutex);
        al_rest(0.001);
        al_lock_mutex(data->mutex);
    }

    strncpy(data->msg_in, msg, sizeof(data->msg_in) - 1);
    data->msg_in[sizeof(data->msg_in) - 1] = '\0';
    data->evento = true;
    printf("Mensagem no transporte: %s\n", data->msg_in);

    al_signal_cond(data->cond);
    al_unlock_mutex(data->mutex);
}

void *chatClient(ALLEGRO_THREAD *thread, void *arg) {
    MSG_C *msg = (MSG_C *)arg;

    while (!al_get_thread_should_stop(thread)) {
        char buffer_ten[256];
        al_lock_mutex(msg->mutex);
        int conexao = msg->conexao;
        al_unlock_mutex(msg->mutex);

#if defined(_WIN32) || defined(WIN32)
        int receb = recv(conexao, buffer_ten, sizeof(buffer_ten) - 1, 0);
#else
        int receb = recv(conexao, buffer_ten, sizeof(buffer_ten) - 1, MSG_DONTWAIT);
#endif

        if (receb > 0) {
            al_lock_mutex(msg->mutex);
            buffer_ten[receb] = '\0';
            buffer_ten[strcspn(buffer_ten, "\r\n")] = '\0';
            trim(buffer_ten);

            printf("Correios!!! %s\n", buffer_ten);

            if (strncmp(buffer_ten, "INIT", 4) == 0 && (buffer_ten[4] == ' ' || buffer_ten[4] == '\0')) {
                char *ininome = buffer_ten + 4;

                while (*ininome == ' ') ininome++;

                snprintf(msg->nomeDupla, sizeof(msg->nomeDupla), "%s", ininome);
                printf("Nome da dupla recebido: '%s'\n", msg->nomeDupla);
            }else if (strcasecmp(buffer_ten, "FIM") == 0) {
                msg->finalizar = true;
            } else {
                strcpy(msg->msg_in, buffer_ten);
                strcpy(msg->msg_out, buffer_ten);

                if (strcasecmp(msg->msg_in, msg->resposta) == 0) {
                    printf("Acertou!\n");
                    msg->venceu = true;
                    msg->tent->acertou = true;
                } else {
                    msg->tent->acertou = false;
                }
                msg->tent->povoado = true;
                msg->evento = true;
            }
            al_unlock_mutex(msg->mutex);
        } else {
            al_rest(0.001);
        }
    }
    return NULL;
}
