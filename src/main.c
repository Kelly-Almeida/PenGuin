#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <string.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_ttf.h> 

#include "conexao/checkip.h"
#include "conexao/adivinhador/processServer.h"
#include "infraestrutura/infra.h"
#include "infraestrutura/text.h"
#include "infraestrutura/som.h"
#include "dados/csv.h"
#include "conexao/desenhista/processClient.h"
#include "grafico/cores/cores.h"
#include "conexao/chat/chat.h"
#include "grafico/telas/telas.h"
#include <allegro5/allegro_native_dialog.h>

#define FPS 60
#define TOTAL_RODADAS 3   /* 1 fácil + 1 média + 1 difícil; depois disso a partida acaba */

/* Nome usado pelo cliente no placar se o servidor não mandar o nome da dupla (INIT) */
#define NOME_DUPLA_CLIENTE "Loren ipsum"

int main() {
    /****************** Inicialização *******************/
    /* Nomes usados pelo Allegro na pasta de dados do usuário (onde ficam os recordes no Windows):
     * %APPDATA%\Saguins\PenGuin\. "Saguins" é o mesmo Manufacturer do instalador. */
    al_set_org_name("Saguins");
    al_set_app_name("PenGuin");
    if (!al_init()) {
        mensError("Falha ao inicializar o Allegro!\n");
        return -1;
    }
    if (!al_init_primitives_addon()) {
        mensError("Falha ao inicializar a biblioteca de primitivas!\n");
        return -1;
    }
    if (!al_init_image_addon()) {
        mensError("Falha ao inicializar a biblioteca de IO de imagens!\n");
        return -1;
    }
    if (!al_init_font_addon() || !al_init_ttf_addon()) {
        mensError("Erro ao inicializar as bibliotecas de fontes!\n");
        return -1;
    }
    /* Janela "Salvar como" do sistema (botão do disquete). Sem ela o jogo roda, só não salva. */
    if (!al_init_native_dialog_addon()) {
        fprintf(stderr, "Aviso: janelas nativas indisponíveis, não será possível salvar os desenhos.\n");
    }


    ALLEGRO_MONITOR_INFO info;
    TELA telinha;
    al_get_monitor_info(0, &info);
    telinha.x = info.x2 - info.x1 - 100;
    telinha.y = info.y2 - info.y1 - 50;

    ALLEGRO_DISPLAY *tela = al_create_display(telinha.x, telinha.y);
    if (!tela) return -1;
    al_set_window_title(tela, "PenGuin ❤️");

    ALLEGRO_BITMAP* icone = al_load_bitmap("./resources/ico/icon1.png"); // ou .ico
    if (icone != NULL) {
        al_set_display_icon(tela, icone);
    }
    else {
        printf("Não encontrado o ícone\n");
    }

    /****************** Check IP *******************/
    char ip[INET_ADDRSTRLEN];
    int r;

#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "WSAStartup falhou\n");
        al_destroy_display(tela);
        return 1;
    }
#endif

    r = obter_ip_rede(ip, sizeof(ip));
#ifdef _WIN32
    WSACleanup();
#endif

    if (r != 0) {
        fprintf(stderr, "Nenhuma rede (cabo ou Wi-Fi) com IPv4 encontrada\n");
        fprintf(stderr, "Usando localhost...\n");
        strcpy(ip, "127.0.0.1");
    }

    printf("IP da rede: %s\n", ip);

    ALLEGRO_TIMER *timer = al_create_timer(1.0 / FPS);
    ALLEGRO_TIMER *blink = al_create_timer(0.5);
    if (!timer || !blink) {
        if (timer) al_destroy_timer(timer);
        if (blink) al_destroy_timer(blink);
        al_destroy_display(tela);
        return -1;
    }
    som_init();   /* se falhar, o jogo continua sem som (o aviso sai no terminal) */
    if (!al_install_mouse() || !al_install_keyboard()) {
        al_destroy_timer(timer);
        al_destroy_timer(blink);
        al_destroy_display(tela);
        return -1;
    }
    al_set_system_mouse_cursor(tela, ALLEGRO_SYSTEM_MOUSE_CURSOR_DEFAULT);

    ALLEGRO_EVENT_QUEUE *fila_eventos = al_create_event_queue();
    if (!fila_eventos) {
        al_destroy_timer(timer);
        al_destroy_timer(blink);
        al_destroy_display(tela);
        return -1;
    }

    ALLEGRO_FONT *font = al_load_font("./resources/Roboto-Regular.ttf", 25, 0);
    ALLEGRO_FONT *fontMaior = al_load_font("./resources/Roboto-Regular.ttf", 35, 0);
    ALLEGRO_FONT *fontPixel = al_load_font("./resources/PressStart2P.ttf", 40, 0);
    if (!font || !fontMaior || !fontPixel) {
        if (font) al_destroy_font(font);
        if (fontMaior) al_destroy_font(fontMaior);
        if (fontPixel) al_destroy_font(fontPixel);
        al_destroy_event_queue(fila_eventos);
        al_destroy_timer(timer);
        al_destroy_timer(blink);
        al_destroy_display(tela);
        mensError("Não foi possível carregar as fontes!\n");
        return -1;
    }

    ALLEGRO_BITMAP *coracao = al_load_bitmap("resources/coracao.png");
    ALLEGRO_BITMAP *logo = al_load_bitmap("resources/logo.png");
    ALLEGRO_BITMAP *livros = al_load_bitmap("resources/livros.png");
    if (!coracao || !logo || !livros) {
        if (coracao) al_destroy_bitmap(coracao);
        if (logo) al_destroy_bitmap(logo);
        if (livros) al_destroy_bitmap(livros);
        al_destroy_font(font);
        al_destroy_font(fontMaior);
        al_destroy_font(fontPixel);
        al_destroy_event_queue(fila_eventos);
        al_destroy_timer(timer);
        al_destroy_timer(blink);
        al_destroy_display(tela);
        mensError("Falha ao carregar as imagens!\n");
        return -1;
    }

    al_register_event_source(fila_eventos, al_get_mouse_event_source());
    al_register_event_source(fila_eventos, al_get_display_event_source(tela));
    al_register_event_source(fila_eventos, al_get_timer_event_source(timer));
    al_register_event_source(fila_eventos, al_get_timer_event_source(blink));
    al_register_event_source(fila_eventos, al_get_keyboard_event_source());

    al_start_timer(timer);
    al_start_timer(blink);

    COR_RGB COR = PRETO;
    short espessura = 3;
    VEC ponto = {0, 0}, ponto_inicial = {0, 0}, ponto_canvas = {0, 0};

    float scaling = 0.25f;
    float x_offset = telinha.x * 0.15f;
    float y_offset = telinha.y * 0.15f;
    float border[4] = { x_offset, y_offset, telinha.x - x_offset, telinha.y - y_offset };

    double canvas_w = border[2] - border[0];
    double canvas_h = border[3] - border[1];

    ALLEGRO_BITMAP *canvas = al_create_bitmap(canvas_w * scaling, canvas_h * scaling);
    al_set_target_bitmap(canvas);
    al_clear_to_color(al_map_rgb(BRANCO.r, BRANCO.g, BRANCO.b));
    al_set_target_backbuffer(tela);

    srand(time(NULL));

    bool desenhar = false, redesenhar = false;
    printf("Abrindo o arquivo...!\n");
    FILE *file = fopen("resources/palavra em ingles_dicas preenchidas.csv", "r");
    if (!file) {
        mensError("Erro ao abrir o arquivo!\n");
    }

    deck *faceis   = novo_deck(file, '0');
    deck *medias   = novo_deck(file, '1');
    deck *dificeis = novo_deck(file, '2');
    deck *dificuldades[3] = {faceis, medias, dificeis};
    if (file) fclose(file);

    FILA *filaDeTracos = criarFila();

    const struct COR PRETO_PALE    = {al_map_rgb(PRETO.r, PRETO.g, PRETO.b),       {40, 200, 200, 250}};
    const struct COR VERMELHO_PALE = {al_map_rgb(VERMELHO.r, VERMELHO.g, VERMELHO.b), {40, 265, 200, 315}};
    const struct COR AMARELO_PALE  = {al_map_rgb(AMARELO.r, AMARELO.g, AMARELO.b),  {40, 330, 200, 380}};
    const struct COR AZUL_PALE     = {al_map_rgb(AZUL.r, AZUL.g, AZUL.b),           {40, 395, 200, 445}};
    const struct COR LARANJA_PALE  = {al_map_rgb(LARANJA.r, LARANJA.g, LARANJA.b),  {40, 460, 200, 510}};
    const struct COR ROXO_PALE     = {al_map_rgb(ROXO.r, ROXO.g, ROXO.b),           {40, 525, 200, 575}};
    const struct COR BRANCO_PALE   = {al_map_rgb(BRANCO.r, BRANCO.g, BRANCO.b),     {40, 590, 200, 640}};

    bool game = true;

    while (game) {
        bool round = true;

        MSG_C dadosC = {0};
        dadosC.mutex = al_create_mutex();
        dadosC.cond  = al_create_cond();

        MSG_S dados = {0};
        dados.mutex = al_create_mutex();
        dados.cond  = al_create_cond();


        TENT tent = {0};
        dados.msg_c = &dadosC;
        dadosC.tent = &tent;
        dadosC.resposta = "NADA";

        /****************** Tela de escolha: servidor ou cliente *******************/
        char ip_servidor[INET_ADDRSTRLEN] = "127.0.0.1";   /* IP digitado pelo cliente */
        char nome_dupla[32] = "";                          /* nome digitado pelo servidor (placar) */
        int escolha;
        musica_tocar(MUSICA_MENU, true);   /* continua tocando entre as telas do menu */
        while (true) {
            escolha = menuEscolha(telinha, fila_eventos, logo, ip);
            if (escolha == -1) break;   /* janela fechada */

            if (escolha == 2) {         /* botão "Recordes": mostra o placar e volta ao menu */
                if (!telaRecordes(telinha, fila_eventos, logo, -1)) { escolha = -1; break; }
                continue;
            }

            //int r;
            if (escolha == 1)
                r = telaDigitarIP(telinha, fila_eventos, logo, blink, ip_servidor, sizeof(ip_servidor));
            else
                r = telaNomeDupla(telinha, fila_eventos, logo, blink, nome_dupla, sizeof(nome_dupla));

            if (r == 1) break;                       /* confirmado */
            if (r == -1) { escolha = -1; break; }    /* janela fechada */
            /* r == 0: Esc, volta para o menu */
        }

        if (escolha == -1) {
            al_destroy_mutex(dados.mutex);
            al_destroy_cond(dados.cond);
            al_destroy_mutex(dadosC.mutex);
            al_destroy_cond(dadosC.cond);
            break;
        }

        bool cliente = (escolha == 1);
        if (cliente) printf("IP do servidor: %s\n", ip_servidor);
        else printf("Nome da dupla: %s\n", nome_dupla);
        snprintf(dados.ip_servidor, sizeof(dados.ip_servidor), "%s", ip_servidor);
        strcpy(dadosC.nomeDupla, nome_dupla);

        TextBox box;
        bool cursor_visible = true;

        if (!cliente) {
            textbox_init(&box, 350, telinha.y - 120, (telinha.x - 300) - 350, 80, 255);
            box.focused = false;
        }

        /****************** Loop das rodadas *******************/
        int pontuacao = 0;
        bool sair = false;
        int quantRounds = 0;

        while (round) {
            musica_tocar(MUSICA_JOGO, true);

            int DIFICULDADE;
            if (quantRounds < 1) DIFICULDADE = 0;        /* 1ª rodada: fácil   */
            else if (quantRounds < 2) DIFICULDADE = 1;   /* 2ª rodada: média   */
            else DIFICULDADE = 2;                        /* 3ª rodada: difícil */

            int indice = rand() % dificuldades[DIFICULDADE]->tamanho;

            TRACO *traco_novo = NULL;
            desenhar = false;

            /* Reseta estado compartilhado antes de iniciar a thread da rodada */
            al_lock_mutex(dadosC.mutex);
            dadosC.contador = 0;
            dadosC.evento = false;
            dadosC.finalizar = false;
            dadosC.venceu = false;
            dadosC.conexao = -1;
            dadosC.tent->acertou = false;
            dadosC.tent->povoado = false;
            dadosC.resposta = dificuldades[DIFICULDADE]->frases[indice].ingles;
            al_unlock_mutex(dadosC.mutex);

            al_lock_mutex(dados.mutex);
            dados.contador = 0;
            dados.evento = false;
            al_unlock_mutex(dados.mutex);

            /* Cria e inicia a thread de rede específica desta rodada */
            ALLEGRO_THREAD *socket = NULL;
            if (cliente) {
                socket = al_create_thread(client, &dados);
            } else {
                socket = al_create_thread(sock, &dados);
            }
            al_start_thread(socket);

            int tentativas = 3;
            bool vitoria = false;
            CHATM chat;
            chat.chatzinho = false;
            chat.quant = 0;

            limparCanvas(canvas, BRANCO, tela, filaDeTracos);


            while (tentativas != 0 && !vitoria) {
                if (!cliente) {
                    al_lock_mutex(dados.mutex);
                    if (dados.evento == 1) {
                        RESP resposta = tratamento(dados.msg_in);

                        if (strcmp(resposta.comando, "TRSP") == 0 || strcmp(resposta.comando, "NEWP") == 0) {
                            if (resposta.corR >= 0 && resposta.corR <= 255 &&
                                resposta.corG >= 0 && resposta.corG <= 255 &&
                                resposta.corB >= 0 && resposta.corB <= 255) {

                                if (strcmp(resposta.comando, "TRSP") == 0) {
                                    if (traco_novo != NULL) {
                                        pushFila(filaDeTracos, traco_novo);
                                    }
                                    COR_RGB cor = {resposta.corR, resposta.corG, resposta.corB};
                                    al_set_target_bitmap(canvas);
                                    al_draw_filled_circle(resposta.p1.x, resposta.p1.y, resposta.espessura, al_map_rgb(cor.r, cor.g, cor.b));
                                    al_set_target_backbuffer(tela);

                                    traco_novo = criarTraco(cor, resposta.espessura, resposta.p1);
                                    ponto_inicial = resposta.p1;
                                }
                                else if (strcmp(resposta.comando, "NEWP") == 0) {
                                    if (traco_novo != NULL && resposta.p1.x >= 0 && resposta.p1.y >= 0) {
                                        COR_RGB cor = {resposta.corR, resposta.corG, resposta.corB};
                                        al_set_target_bitmap(canvas);
                                        addPontos(traco_novo, resposta.p1);
                                        desenharCirc(ponto_inicial, resposta.p1, cor, resposta.espessura);
                                        al_set_target_backbuffer(tela);
                                        ponto_inicial = resposta.p1;
                                    }
                                }
                            }
                        }
                        else if (strcmp(resposta.comando, "NEWT") == 0) {
                            if (traco_novo != NULL) {
                                pushFila(filaDeTracos, traco_novo);
                                traco_novo = NULL;
                            }
                        }
                        else if (strcmp(resposta.comando, "LIMP") == 0) {
                            if (traco_novo != NULL) {
                                pushFila(filaDeTracos, traco_novo);
                                traco_novo = NULL;
                            }
                            limparCanvas(canvas, BRANCO, tela, filaDeTracos);
                        }
                        else if (strcmp(resposta.comando, "UNDO") == 0) {
                            undo(filaDeTracos, canvas, tela);
                        }
                        else if (strcmp(resposta.comando, "FIMP") == 0) {
                            round = false;
                            tentativas = 0;
                        }
                        else if (strcmp(resposta.comando, "TENT") == 0) {
                            if (resposta.acertou) {
                                vitoria = true;
                                printf("Acertou!!!\n");
                                switch (tentativas) {
                                    case 1: pontuacao += 10; break;
                                    case 2: pontuacao += 50; break;
                                    case 3: pontuacao += 100; break;
                                }
                                printf("Pontuacao: %d\n", pontuacao);
                                transpServer(&dadosC, "FIM");
                            } else {
                                tentativas--;
                                printf("Tentativas restantes: %d\n", tentativas);
                            }

                            if (tentativas == 0 && !vitoria) {
                                transpServer(&dadosC, "FIM");
                            }
                        }
                        else if (strcmp(resposta.comando, "INIT") == 0) {
                            char msgForm[256];
                            snprintf(msgForm, sizeof(msgForm), "INIT %s", nome_dupla);
                            transpServer(&dadosC, msgForm);
                        }

                        dados.evento = 0;
                    }
                    al_unlock_mutex(dados.mutex);
                }
                else {
                    al_lock_mutex(dados.msg_c->mutex);

                    if (dados.msg_c->evento) {
                        if (chat.quant < 3) {
                            strncpy(chat.msg[chat.quant], dados.msg_c->msg_out, 255);
                            chat.msg[chat.quant][255] = '\0';
                            chat.quant++;
                        } else {
                            strcpy(chat.msg[0], chat.msg[1]);
                            strcpy(chat.msg[1], chat.msg[2]);
                            strncpy(chat.msg[2], dados.msg_c->msg_out, 255);
                            chat.msg[2][255] = '\0';
                        }

                        /* Errou: desconta a tentativa, mas nunca chega a 0 aqui. Quem encerra a
                         * rodada do cliente é o "FIM" do servidor (finalizar, logo abaixo).
                         * Se o cliente saísse sozinho no 3º erro, a thread client() seria parada
                         * antes de enviar o "TENT 0" e o servidor ficaria esperando para sempre. */
                        if (!dados.msg_c->venceu && tentativas > 1) {
                            tentativas--;
                        }
                        dados.msg_c->evento = false;
                    }

                    if (dados.msg_c->finalizar) {
                        vitoria = dados.msg_c->venceu;
                        if (vitoria) {
                            switch (tentativas) {
                                case 3: pontuacao += 100; break;
                                case 2: pontuacao += 50;  break;
                                case 1: pontuacao += 10;  break;
                            }
                        }
                        tentativas = 0;
                        dados.msg_c->finalizar = false;
                    }

                    al_unlock_mutex(dados.msg_c->mutex);
                }

                ALLEGRO_EVENT evento;
                bool t_evento = al_wait_for_event_timed(fila_eventos, &evento, 0.02);

                if (!t_evento) {
                    continue;
                }

                if (evento.type == ALLEGRO_EVENT_TIMER) {
                    if (evento.any.source == al_get_timer_event_source(timer)) {
                        redesenhar = true;
                    }
                    if (evento.any.source == al_get_timer_event_source(blink)) {
                        cursor_visible = !cursor_visible;
                        redesenhar = true;
                    }
                }
                else if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
                    if (evento.mouse.button == 1) {
                        ponto.x = evento.mouse.x;
                        ponto.y = evento.mouse.y;

                        if (ponto.x >= PRETO_PALE.coordenadas[0] && ponto.x <= PRETO_PALE.coordenadas[2] && ponto.y >= PRETO_PALE.coordenadas[1] && ponto.y <= PRETO_PALE.coordenadas[3] && cliente) COR = PRETO;
                        else if (ponto.x >= VERMELHO_PALE.coordenadas[0] && ponto.x <= VERMELHO_PALE.coordenadas[2] && ponto.y >= VERMELHO_PALE.coordenadas[1] && ponto.y <= VERMELHO_PALE.coordenadas[3] && cliente) COR = VERMELHO;
                        else if (ponto.x >= AMARELO_PALE.coordenadas[0] && ponto.x <= AMARELO_PALE.coordenadas[2] && ponto.y >= AMARELO_PALE.coordenadas[1] && ponto.y <= AMARELO_PALE.coordenadas[3] && cliente) COR = AMARELO;
                        else if (ponto.x >= AZUL_PALE.coordenadas[0] && ponto.x <= AZUL_PALE.coordenadas[2] && ponto.y >= AZUL_PALE.coordenadas[1] && ponto.y <= AZUL_PALE.coordenadas[3] && cliente) COR = AZUL;
                        else if (ponto.x >= BRANCO_PALE.coordenadas[0] && ponto.x <= BRANCO_PALE.coordenadas[2] && ponto.y >= BRANCO_PALE.coordenadas[1] && ponto.y <= BRANCO_PALE.coordenadas[3] && cliente) COR = BRANCO;
                        else if (ponto.x >= LARANJA_PALE.coordenadas[0] && ponto.x <= LARANJA_PALE.coordenadas[2] && ponto.y >= LARANJA_PALE.coordenadas[1] && ponto.y <= LARANJA_PALE.coordenadas[3] && cliente) COR = LARANJA;
                        else if (ponto.x >= ROXO_PALE.coordenadas[0] && ponto.x <= ROXO_PALE.coordenadas[2] && ponto.y >= ROXO_PALE.coordenadas[1] && ponto.y <= ROXO_PALE.coordenadas[3] && cliente) COR = ROXO;
                        else if (ponto.x >= 120 && ponto.y >= (telinha.y * 0.9) && ponto.x <= 160 && ponto.y <= (40 + telinha.y * 0.9) && cliente) {
                            espessura++;
                            if (espessura > 10) espessura = 10;
                        } else if (ponto.x >= 190 && ponto.y >= (telinha.y * 0.9) && ponto.x <= 230 && ponto.y <= (40 + telinha.y * 0.9) && cliente) {
                            espessura--;
                            if (espessura < 1) espessura = 1;
                        } else if (!cliente) {
                            box.focused = point_in(&box, evento.mouse.x, evento.mouse.y);
                            if (box.focused)
                                textbox_click(&box, font, evento.mouse.x);
                            cursor_visible = true;
                        }

                        ponto_canvas.x = (ponto.x - x_offset) * scaling;
                        ponto_canvas.y = (ponto.y - y_offset) * scaling;

                        if (ponto.x - x_offset >= 0 && ponto.x - x_offset <= canvas_w &&
                            ponto.y - y_offset >= 0 && ponto.y - y_offset <= canvas_h && cliente) {

                            if (traco_novo != NULL) {
                                pushFila(filaDeTracos, traco_novo);
                            }
                            ponto_inicial = ponto_canvas;
                            traco_novo = criarTraco(COR, espessura, ponto_canvas);
                            desenhar = true;

                            al_set_target_bitmap(canvas);
                            al_draw_filled_circle(ponto_canvas.x, ponto_canvas.y, espessura, al_map_rgb(COR.r, COR.g, COR.b));
                            al_set_target_backbuffer(tela);

                            char msg_env[256];
                            snprintf(msg_env, sizeof(msg_env), "TRSP %d %d %d %d %d %d",
                                     ponto_canvas.x, ponto_canvas.y, espessura, COR.r, COR.g, COR.b);
                            transpCliente(&dados, msg_env);
                        }
                    }
                }
                else if (evento.type == ALLEGRO_EVENT_MOUSE_AXES && cliente) {
                    ponto.x = evento.mouse.x;
                    ponto.y = evento.mouse.y;

                    ponto_canvas.x = (ponto.x - x_offset) * scaling;
                    ponto_canvas.y = (ponto.y - y_offset) * scaling;

                    if (desenhar && traco_novo) {
                        int dx = abs(ponto_canvas.x - ponto_inicial.x);
                        int dy = abs(ponto_canvas.y - ponto_inicial.y);

                        /* Só desenha o ponto que também é enviado: assim o traço do cliente é
                         * idêntico ao do servidor (antes o cliente desenhava cada movimento do
                         * mouse e o servidor só os pontos enviados, e o traço ficava mais fino lá). */
                        if (dx >= 2 || dy >= 2) {
                            al_set_target_bitmap(canvas);
                            addPontos(traco_novo, ponto_canvas);
                            desenharCirc(ponto_inicial, ponto_canvas, COR, espessura);
                            al_set_target_backbuffer(tela);

                            char msg_env[256];
                            snprintf(msg_env, sizeof(msg_env), "NEWP %d %d %d %d %d %d",
                                     ponto_canvas.x, ponto_canvas.y, espessura, COR.r, COR.g, COR.b);
                            transpCliente(&dados, msg_env);

                            ponto_inicial = ponto_canvas;
                        }
                    } else {
                        ponto_inicial = ponto_canvas;
                    }
                }
                else if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP) {
                    if (evento.mouse.button == 1 && desenhar && cliente) {
                        if (traco_novo != NULL) {
                            pushFila(filaDeTracos, traco_novo);
                            traco_novo = NULL;
                        }
                        desenhar = false;
                        transpCliente(&dados, "NEWT");
                    }
                }
                else if (evento.type == ALLEGRO_EVENT_KEY_CHAR && !cliente) {
                    if (evento.keyboard.keycode == ALLEGRO_KEY_TAB) {
                        box.focused = !box.focused;
                    }
                    else if (box.focused && textbox_key_char(&box, font, &evento.keyboard)) {
                        char msg_env[256];
                        al_ustr_to_buffer(box.text, msg_env, sizeof(msg_env));

                        printf("Submitted: %s\n", msg_env);
                        al_ustr_truncate(box.text, 0);
                        box.cursor = box.scroll = 0;

                        if (msg_env[0] != '\0') {
                            if (chat.quant < 3) {
                                strcpy(chat.msg[chat.quant], msg_env);
                                chat.quant++;
                            } else {
                                strcpy(chat.msg[0], chat.msg[1]);
                                strcpy(chat.msg[1], chat.msg[2]);
                                strcpy(chat.msg[2], msg_env);
                            }
                            transpServer(&dadosC, msg_env);
                        }
                    }
                    cursor_visible = true;
                    al_set_timer_count(blink, 0);
                }
                else if (evento.type == ALLEGRO_EVENT_KEY_DOWN) {
                    if (evento.keyboard.keycode == ALLEGRO_KEY_Q && (evento.keyboard.modifiers & ALLEGRO_KEYMOD_CTRL)) {
                        al_save_bitmap("teste.bmp", canvas);

                        if (cliente) {
                            transpCliente(&dados, "FIMP");
                        }
                        tentativas = 0;
                        round = false;
                        sair = true;
                        game = false;
                    }
                    else if (evento.keyboard.keycode == ALLEGRO_KEY_R && (evento.keyboard.modifiers & ALLEGRO_KEYMOD_CTRL) && cliente) {
                        if (traco_novo != NULL) {
                            pushFila(filaDeTracos, traco_novo);
                            traco_novo = NULL;
                        }
                        limparCanvas(canvas, BRANCO, tela, filaDeTracos);
                        transpCliente(&dados, "LIMP");
                    }
                    else if (evento.keyboard.keycode == ALLEGRO_KEY_PAD_PLUS && (evento.keyboard.modifiers & ALLEGRO_KEYMOD_CTRL) && cliente) {
                        espessura++;
                        if (espessura > 10) espessura = 10;
                    }
                    else if (evento.keyboard.keycode == ALLEGRO_KEY_PAD_MINUS && (evento.keyboard.modifiers & ALLEGRO_KEYMOD_CTRL) && cliente) {
                        espessura--;
                        if (espessura < 1) espessura = 1;
                    }
                    else if (evento.keyboard.keycode == ALLEGRO_KEY_Z && (evento.keyboard.modifiers & ALLEGRO_KEYMOD_CTRL) && cliente) {
                        undo(filaDeTracos, canvas, tela);
                        transpCliente(&dados, "UNDO");
                    }
                }
                else if (evento.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
                    round = false;
                    tentativas = 0;
                    sair = true;
                    game = false;
                }

                // --- ATUALIZAÇÃO DO DISPLAY ---
                if (redesenhar && al_is_event_queue_empty(fila_eventos)) {
                    redesenhar = false;

                    telaPrincipal(telinha, font, dificuldades[DIFICULDADE], indice, cliente, DIFICULDADE);

                    if (cliente) {
                        al_draw_filled_rectangle(telinha.x * 0.01 - 5, telinha.y * 0.88 - 5, telinha.x * 0.01 + 80, (telinha.y * 0.88) + 80, al_map_rgb(BRANCO.r, BRANCO.g, BRANCO.b));
                        al_draw_filled_circle(telinha.x * 0.01 + 37, telinha.y * 0.88 + 35.5, espessura / scaling, al_map_rgb(COR.r, COR.g, COR.b));
                    } else {
                        al_draw_filled_rounded_rectangle(telinha.x * 0.42, -20, 280 + telinha.x * 0.5, 110, 15, 15, al_map_rgba(0, 0, 0, 90));
                        char tentativasChar[4];
                        snprintf(tentativasChar, sizeof(tentativasChar), "%d", tentativas);
                        al_draw_text(fontMaior, PRETO_PALE.cor, telinha.x * 0.5, 35, 0, tentativasChar);
                        al_draw_text(font, al_map_rgb(0, 100, 180), telinha.x * 0.02, 160, ALLEGRO_ALIGN_LEFT, "IP da sala:");
                        al_draw_text(font, al_map_rgb(0, 0, 0), telinha.x * 0.02, 200, ALLEGRO_ALIGN_LEFT, ip);
                        al_draw_scaled_bitmap(coracao, 0, 0, 250, 250, 1000, 20, 75, 75, 0);
                        al_draw_scaled_bitmap(livros, 0, 0, al_get_bitmap_width(livros), al_get_bitmap_height(livros), 50, telinha.y - 250, 200, 200, 0);
                    }

                    al_draw_filled_rounded_rectangle(30, 20, 250, 120, 15, 15, BRANCO_PALE.cor);
                    al_draw_scaled_bitmap(logo, 0, 0, 600, 220, 30, 30, 220, 80, 0);
                    al_draw_scaled_bitmap(canvas, 0.0, 0.0, canvas_w * scaling, canvas_h * scaling, x_offset, y_offset, canvas_w, canvas_h, 0);


                    chatzinho(&chat, telinha, 150, font);

                    if (!cliente) {
                        textbox_draw(&box, font, cursor_visible);
                    }

                    al_flip_display();
                }
            }

            if (traco_novo != NULL) {
                pushFila(filaDeTracos, traco_novo);
                traco_novo = NULL;
            }

            /* Aguarda brevemente o envio de "FIM" antes de encerrar a thread da rodada */
            if (!cliente) {
                al_rest(0.05);
            }

            if (socket != NULL) {
                al_set_thread_should_stop(socket);
                al_join_thread(socket, NULL);
                al_destroy_thread(socket);
                socket = NULL;
            }

            if (sair || !game) break;

            printf("Pontuacao final da rodada: %d\n", pontuacao);
            musica_tocar(vitoria ? MUSICA_VITORIA : MUSICA_DERROTA, false);   /* toca uma vez */
            bool ultima = (quantRounds + 1 >= TOTAL_RODADAS);   /* esta foi a última rodada? */
            /* nome sugerido para salvar o desenho: PenGuin_<dupla>_rodada<N>.png */
            char nome_desenho[320];
            al_lock_mutex(dadosC.mutex);
            snprintf(nome_desenho, sizeof(nome_desenho), "PenGuin_%s_rodada%d.png",
                     !cliente ? nome_dupla : (dadosC.nomeDupla[0] ? dadosC.nomeDupla : NOME_DUPLA_CLIENTE),
                     quantRounds + 1);
            al_unlock_mutex(dadosC.mutex);
            for (char *c = nome_desenho; *c; c++)   /* tira caracteres que não podem ir em nome de arquivo */
                if (strchr(" /\\:*?\"<>|", *c)) *c = '_';

            round = telaBase(telinha, ultima ? "recordes" : "continuar", fontPixel, fila_eventos, vitoria, false, pontuacao,
                             canvas, 1.0f / scaling, nome_desenho);
            if (!round) {   /* telaBase só retorna false se a janela foi fechada (vitória ou derrota) */
                sair = true;
                game = false;
            }

            if (!vitoria) round = false;
            quantRounds++;
            if (quantRounds >= TOTAL_RODADAS) round = false;   /* venceu todas: fim da partida */
        }

        /****************** Salva a pontuação no placar *******************/
        /* Cada computador grava o seu próprio recordes.csv (na pasta de onde o jogo roda).
         * O servidor usa o nome digitado; o cliente, o nome recebido do servidor. */
        int posicao = -1;   /* posição desta partida no placar (-1 = não salvou) */
        if (pontuacao > 0) {
            /* o cliente usa o nome que o servidor mandou no INIT; se não chegou, usa o nome fixo */
            char nome_placar[256];
            al_lock_mutex(dadosC.mutex);
            snprintf(nome_placar, sizeof(nome_placar), "%s",
                     !cliente ? nome_dupla : (dadosC.nomeDupla[0] ? dadosC.nomeDupla : NOME_DUPLA_CLIENTE));
            al_unlock_mutex(dadosC.mutex);
            posicao = salvar_pontuacao(ARQUIVO_RECORDES, nome_placar, pontuacao);
            if (posicao >= 0)
                printf("Pontuacao salva: %s;%d (posicao %d)\n", nome_placar, pontuacao, posicao + 1);
        }

        /****************** Tela de recordes *******************/
        /* não mostra se o jogador fechou a janela ou saiu com Ctrl+Q */
        if (game && !telaRecordes(telinha, fila_eventos, logo, posicao))
            game = false;

        al_destroy_mutex(dados.mutex);
        al_destroy_cond(dados.cond);
        al_destroy_mutex(dadosC.mutex);
        al_destroy_cond(dadosC.cond);

        if (!cliente) {
            textbox_destroy(&box);
        }
    }

    destroyFila(filaDeTracos);
    destroy_deck(faceis);
    destroy_deck(medias);
    destroy_deck(dificeis);
    
    al_destroy_font(font);
    al_destroy_font(fontMaior);
    al_destroy_font(fontPixel);

    al_destroy_bitmap(coracao);
    al_destroy_bitmap(logo);
    al_destroy_bitmap(livros);

    al_destroy_bitmap(canvas);
    al_destroy_event_queue(fila_eventos);
    al_destroy_timer(timer);
    al_destroy_timer(blink);
    som_destroy();
    al_destroy_display(tela);
    return 0;
}
