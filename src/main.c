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
#include "dados/csv.h"
#include "conexao/desenhista/processClient.h"
#include "grafico/cores/cores.h"
#include "conexao/chat/chat.h"
#include "grafico/telas/telas.h"

#define FPS 60

void mensError(const char msg[]) {
    perror(msg);
}

/* Tela de escolha entre servidor e cliente.
 * Retorna 0 = servidor, 1 = cliente, -1 = janela fechada (sair). */
static int menuEscolha(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_FONT *font,
                       ALLEGRO_FONT *fontMaior, ALLEGRO_BITMAP *logo, const char *ip_host) {
    const float bw = 400, bh = 110, gap = 40;
    const float bx = (telinha.x - bw) / 2;
    const float by_serv = telinha.y / 2.0f - bh - gap / 2;
    const float by_cli  = telinha.y / 2.0f + gap / 2;

    int hover = -1;          /* botão sob o mouse: 0, 1 ou -1 */
    bool redesenhar = true;

    while (true) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(fila, &ev);

        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            return -1;
        }
        else if (ev.type == ALLEGRO_EVENT_TIMER) {
            redesenhar = true;
        }
        else if (ev.type == ALLEGRO_EVENT_MOUSE_AXES ||
                 ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
            float mx = ev.mouse.x, my = ev.mouse.y;
            hover = -1;
            if (mx >= bx && mx <= bx + bw) {
                if (my >= by_serv && my <= by_serv + bh) hover = 0;
                else if (my >= by_cli && my <= by_cli + bh) hover = 1;
            }
            if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && ev.mouse.button == 1 && hover != -1) {
                return hover;
            }
        }

        if (redesenhar && al_is_event_queue_empty(fila)) {
            redesenhar = false;

            al_clear_to_color(al_map_rgb(230, 240, 255));
            al_draw_scaled_bitmap(logo, 0, 0, 600, 220,
                                  (telinha.x - 440) / 2.0f, telinha.y * 0.08, 440, 160, 0);
            al_draw_text(fontMaior, al_map_rgb(30, 30, 40), telinha.x / 2.0f, by_serv - 90,
                         ALLEGRO_ALIGN_CENTRE, "Como você quer jogar?");

            const char *rotulos[2] = { "Servidor (Adivinhar)", "Cliente (Desenhar)" };
            const float ys[2] = { by_serv, by_cli };
            const int alt_maior = al_get_font_line_height(fontMaior);
            const int alt_menor = al_get_font_line_height(font);
            for (int i = 0; i < 2; i++) {
                ALLEGRO_COLOR fundo = (hover == i) ? al_map_rgb(90, 140, 230) : al_map_rgb(60, 100, 190);
                al_draw_filled_rounded_rectangle(bx, ys[i], bx + bw, ys[i] + bh, 15, 15, fundo);

                if (i == 0) {
                    /* botão do servidor: rótulo + IP deste computador logo abaixo */
                    float topo = ys[i] + (bh - alt_maior - alt_menor) / 2.0f;
                    al_draw_text(fontMaior, al_map_rgb(255, 255, 255), telinha.x / 2.0f, topo,
                                 ALLEGRO_ALIGN_CENTRE, rotulos[i]);
                    char ip_texto[64];
                    snprintf(ip_texto, sizeof(ip_texto), "Seu IP: %s", ip_host);
                    al_draw_text(font, al_map_rgb(210, 225, 255), telinha.x / 2.0f, topo + alt_maior,
                                 ALLEGRO_ALIGN_CENTRE, ip_texto);
                } else {
                    al_draw_text(fontMaior, al_map_rgb(255, 255, 255), telinha.x / 2.0f,
                                 ys[i] + (bh - alt_maior) / 2.0f, ALLEGRO_ALIGN_CENTRE, rotulos[i]);
                }
            }
            al_draw_text(font, al_map_rgb(90, 90, 100), telinha.x / 2.0f, by_cli + bh + 40,
                         ALLEGRO_ALIGN_CENTRE, "Inicie o servidor antes do cliente");

            al_flip_display();
        }
    }
}

/* Confere se o texto é um IPv4 no formato a.b.c.d (cada parte de 0 a 255). */
static bool ipValido(const char *s) {
    int a, b, c, d;
    char resto;
    if (sscanf(s, "%d.%d.%d.%d%c", &a, &b, &c, &d, &resto) != 4) return false;
    return a >= 0 && a <= 255 && b >= 0 && b <= 255 &&
           c >= 0 && c <= 255 && d >= 0 && d <= 255;
}

/* Tela onde o cliente digita o IP do servidor.
 * Retorna 1 = IP confirmado (gravado em ip_out), 0 = voltar ao menu, -1 = janela fechada. */
static int telaDigitarIP(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_FONT *font,
                         ALLEGRO_FONT *fontMaior, ALLEGRO_TIMER *blink,
                         char *ip_out, size_t tam) {
    const float bw = 400, bh = 70;
    const float bx = (telinha.x - bw) / 2;
    const float caixa_y = telinha.y / 2.0f - bh;
    const float botao_y = telinha.y / 2.0f + 40;

    TextBox caixa;
    textbox_init(&caixa, bx, caixa_y, bw, bh, 15);   /* "255.255.255.255" tem 15 caracteres */
    caixa.focused = true;

    bool cursor_visivel = true, redesenhar = true, hover = false;
    const char *erro = NULL;
    int resultado = 0;

    while (true) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(fila, &ev);
        bool confirmar = false;

        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            resultado = -1;
            break;
        }
        else if (ev.type == ALLEGRO_EVENT_TIMER) {
            if (ev.timer.source == blink) cursor_visivel = !cursor_visivel;
            redesenhar = true;
        }
        else if (ev.type == ALLEGRO_EVENT_MOUSE_AXES || ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
            hover = ev.mouse.x >= bx && ev.mouse.x <= bx + bw &&
                    ev.mouse.y >= botao_y && ev.mouse.y <= botao_y + bh;
            if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && ev.mouse.button == 1) {
                caixa.focused = point_in(&caixa, ev.mouse.x, ev.mouse.y);
                if (caixa.focused) textbox_click(&caixa, font, ev.mouse.x);
                if (hover) confirmar = true;
            }
        }
        else if (ev.type == ALLEGRO_EVENT_KEY_CHAR) {
            if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                resultado = 0;
                break;
            }
            /* só aceita números e ponto; teclas de controle (setas, backspace...) passam */
            int ch = ev.keyboard.unichar;
            bool imprimivel = ch >= 32 && ch != 127;
            if (caixa.focused && (!imprimivel || (ch >= '0' && ch <= '9') || ch == '.')) {
                if (textbox_key_char(&caixa, font, &ev.keyboard)) confirmar = true;
            }
            cursor_visivel = true;
            al_set_timer_count(blink, 0);
            erro = NULL;
        }

        if (confirmar) {
            char digitado[32];
            al_ustr_to_buffer(caixa.text, digitado, sizeof(digitado));
            if (digitado[0] == '\0') {
                strncpy(ip_out, "127.0.0.1", tam - 1);   /* vazio = mesmo computador */
                ip_out[tam - 1] = '\0';
                resultado = 1;
                break;
            }
            if (ipValido(digitado)) {
                strncpy(ip_out, digitado, tam - 1);
                ip_out[tam - 1] = '\0';
                resultado = 1;
                break;
            }
            erro = "IP inválido! Use o formato 192.168.0.1";
        }

        if (redesenhar && al_is_event_queue_empty(fila)) {
            redesenhar = false;
            al_clear_to_color(al_map_rgb(230, 240, 255));

            al_draw_text(fontMaior, al_map_rgb(30, 30, 40), telinha.x / 2.0f, caixa_y - 110,
                         ALLEGRO_ALIGN_CENTRE, "Digite o IP do servidor");
            al_draw_text(font, al_map_rgb(90, 90, 100), telinha.x / 2.0f, caixa_y - 55,
                         ALLEGRO_ALIGN_CENTRE, "(deixe vazio para jogar no mesmo computador)");

            textbox_draw(&caixa, fontMaior, cursor_visivel);

            ALLEGRO_COLOR fundo = hover ? al_map_rgb(90, 140, 230) : al_map_rgb(60, 100, 190);
            al_draw_filled_rounded_rectangle(bx, botao_y, bx + bw, botao_y + bh, 15, 15, fundo);
            al_draw_text(fontMaior, al_map_rgb(255, 255, 255), telinha.x / 2.0f,
                         botao_y + (bh - al_get_font_line_height(fontMaior)) / 2,
                         ALLEGRO_ALIGN_CENTRE, "Conectar");

            if (erro)
                al_draw_text(font, al_map_rgb(200, 40, 40), telinha.x / 2.0f, botao_y + bh + 30,
                             ALLEGRO_ALIGN_CENTRE, erro);
            al_draw_text(font, al_map_rgb(90, 90, 100), telinha.x / 2.0f, botao_y + bh + 75,
                         ALLEGRO_ALIGN_CENTRE, "Enter para conectar  -  Esc para voltar");

            al_flip_display();
        }
    }

    textbox_destroy(&caixa);
    return resultado;
}

int main() {
    /****************** Inicialização *******************/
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

    ALLEGRO_MONITOR_INFO info;
    TELA telinha;
    al_get_monitor_info(0, &info);
    telinha.x = info.x2 - info.x1 - 100;
    telinha.y = info.y2 - info.y1 - 50;

    ALLEGRO_DISPLAY *tela = al_create_display(telinha.x, telinha.y);
    if (!tela) return -1;
    al_set_window_title(tela, "PenGuin ❤️");

    /****************** Check IP *******************/
        char ip[INET_ADDRSTRLEN];
        int r;

#ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            fprintf(stderr, "WSAStartup falhou\n");
            return 1;
        }
#endif

        r = obter_ip_ethernet(ip, sizeof(ip));
#ifdef _WIN32
        WSACleanup();
#endif

      if (r != 0) {
          fprintf(stderr, "Nenhuma interface Ethernet com IPv4 encontrada\n");
          fprintf(stderr, "Usando localhost...\n");
          strcpy(ip,"127.0.0.1");
      }

      printf("IP Ethernet: %s\n", ip);

    ALLEGRO_TIMER *timer = al_create_timer(1.0 / FPS);
    ALLEGRO_TIMER *blink = al_create_timer(0.5);
    if (!timer) {
        al_destroy_display(tela);
        return -1;
    }

    if (!al_install_mouse() || !al_install_keyboard()) {
        al_destroy_timer(timer);
        al_destroy_display(tela);
        return -1;
    }
    al_set_system_mouse_cursor(tela, ALLEGRO_SYSTEM_MOUSE_CURSOR_DEFAULT);

    ALLEGRO_EVENT_QUEUE *fila_eventos = al_create_event_queue();
    if (!fila_eventos) {
        al_destroy_timer(timer);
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

    bool round = true, desenhar = false, redesenhar = false;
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

    ALLEGRO_THREAD *socket = NULL;

    const struct COR PRETO_PALE    = {al_map_rgb(PRETO.r, PRETO.g, PRETO.b),       {40, 200, 200, 250}};
    const struct COR VERMELHO_PALE = {al_map_rgb(VERMELHO.r, VERMELHO.g, VERMELHO.b), {40, 265, 200, 315}};
    const struct COR AMARELO_PALE  = {al_map_rgb(AMARELO.r, AMARELO.g, AMARELO.b),  {40, 330, 200, 380}};
    const struct COR AZUL_PALE     = {al_map_rgb(AZUL.r, AZUL.g, AZUL.b),           {40, 395, 200, 445}};
    const struct COR LARANJA_PALE  = {al_map_rgb(LARANJA.r, LARANJA.g, LARANJA.b),  {40, 460, 200, 510}};
    const struct COR ROXO_PALE     = {al_map_rgb(ROXO.r, ROXO.g, ROXO.b),           {40, 525, 200, 575}};
    const struct COR BRANCO_PALE   = {al_map_rgb(BRANCO.r, BRANCO.g, BRANCO.b),     {40, 590, 200, 640}};

    /****************** Tela de escolha: servidor ou cliente *******************/
    char ip_servidor[INET_ADDRSTRLEN] = "127.0.0.1";   /* IP digitado pelo cliente */
    int escolha;
    while (true) {
        escolha = menuEscolha(telinha, fila_eventos, font, fontMaior, logo, ip);
        if (escolha != 1) break;   /* servidor ou janela fechada */

        int r_ip = telaDigitarIP(telinha, fila_eventos, font, fontMaior, blink,
                                 ip_servidor, sizeof(ip_servidor));
        if (r_ip == 1) break;                       /* IP confirmado */
        if (r_ip == -1) { escolha = -1; break; }    /* janela fechada */
        /* r_ip == 0: Esc, volta para o menu */
    }
    if (escolha == -1) round = false;   /* janela fechada no menu: pula o jogo e vai para a limpeza */
    bool cliente = (escolha == 1);
    if (cliente) printf("IP do servidor: %s\n", ip_servidor);

    //else if (!cliente && ponto.x >= 350 && ponto.y >= telinha.y - 120 && ponto.x <= telinha.x - 300 && ponto.y <= telinha.y - 40 )

    TextBox box;
    bool cursor_visible = true;
    ALLEGRO_USTR *last_submitted;
    
    if (!cliente) {
      // void textbox_init(TextBox *tb, float x, float y, float w, float h, int max_chars);
      textbox_init(&box, 350, telinha.y - 120, (telinha.x - 300) - 350, 80, 255);
      box.focused = false;
      last_submitted = al_ustr_new("");
    }


    /****************** Loop do jogo *******************/
    int pontuacao = 0;
    bool sair = false;
    int quantRounds = 0;

    while (round) {
        int DIFICULDADE;

        if (quantRounds < 2) DIFICULDADE = 0;
        else if (quantRounds < 5) DIFICULDADE = 1;
        else DIFICULDADE = 2;


        int indice = rand() % dificuldades[DIFICULDADE]->tamanho;

        TRACO *traco_novo = NULL;
        desenhar = false;

        al_lock_mutex(dadosC.mutex);
        dadosC.contador = 0;
        dadosC.evento = false;
        dadosC.finalizar = false;
        dadosC.venceu = false;
        dadosC.tent->acertou = false;
        dadosC.tent->povoado = false;
        dadosC.resposta = dificuldades[DIFICULDADE]->frases[indice].ingles;
        al_unlock_mutex(dadosC.mutex);

        al_lock_mutex(dados.mutex);
        dados.contador = 0;
        dados.evento = false;
        al_unlock_mutex(dados.mutex);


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

                        if (tentativas == 0) {
                            transpServer(&dadosC, "FIM");
                        }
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

                    if (!dados.msg_c->venceu) {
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
                if (evento.any.source ==  al_get_timer_event_source(timer)){redesenhar = true;}
                if (evento.any.source ==  al_get_timer_event_source(blink)){cursor_visible = !cursor_visible; redesenhar = true;}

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
                    }else if (!cliente) {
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
                    al_set_target_bitmap(canvas);
                    addPontos(traco_novo, ponto_canvas);
                    desenharCirc(ponto_inicial, ponto_canvas, COR, espessura);
                    al_set_target_backbuffer(tela);

                    int dx = abs(ponto_canvas.x - ponto_inicial.x);
                    int dy = abs(ponto_canvas.y - ponto_inicial.y);

                    if (dx >= 2 || dy >= 2) {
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

            else if (evento.type == ALLEGRO_EVENT_KEY_CHAR){
                  if (evento.keyboard.keycode == ALLEGRO_KEY_TAB) {
                    box.focused = !box.focused;
                  }
                  else if (box.focused && textbox_key_char(&box, font, &evento.keyboard)) {
                    char msg_env[256];
                    /* copia ANTES de limpar a caixa; al_ustr_to_buffer trunca com segurança e põe o '\0' */
                    al_ustr_to_buffer(box.text, msg_env, sizeof(msg_env));

                    al_ustr_assign(last_submitted, box.text);
                    printf("Submitted: %s\n", msg_env);
                    al_ustr_truncate(box.text, 0);
                    box.cursor = box.scroll = 0;

                    if (msg_env[0] != '\0') {   /* ignora mensagem vazia */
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
                  // restart blink so the cursor is visible while typing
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
                    tentativas = 0;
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
                    al_draw_scaled_bitmap(coracao, 0, 0, 250, 250, 1000, 20, 75, 75, 0);
                    al_draw_scaled_bitmap(livros, 0, 0, al_get_bitmap_width(livros), al_get_bitmap_height(livros), 50, telinha.y - 250, 200, 200, 0);
                }

                //char pontosTexto[32];
                //snprintf(pontosTexto, sizeof(pontosTexto), "Pontos: %d", pontuacao);
                //al_draw_text(fontMaior, PRETO_PALE.cor, telinha.x - 280, 35, 0, pontosTexto);

                al_draw_filled_rounded_rectangle(30, 20, 250, 120, 15, 15, BRANCO_PALE.cor);
                al_draw_scaled_bitmap(logo, 0, 0, 600, 220, 30, 30, 220, 80, 0);
                al_draw_scaled_bitmap(canvas, 0.0, 0.0, canvas_w * scaling, canvas_h * scaling, x_offset, y_offset, canvas_w, canvas_h, 0);

                chatzinho(&chat, telinha, 150, font);

                if (!cliente) {
                    textbox_draw(&box, font, cursor_visible);
                    al_draw_ustr(font, al_map_rgb(140, 220, 140), 40, 136, 0, last_submitted);
                }

                al_flip_display();
            }
        }

        if (traco_novo != NULL) {
            pushFila(filaDeTracos, traco_novo);
            traco_novo = NULL;
        }

        if (socket != NULL) {
            al_set_thread_should_stop(socket);
            al_join_thread(socket, NULL);
            al_destroy_thread(socket);
            socket = NULL;
        }

        if (sair) break;

        printf("Pontuacao final da rodada: %d\n", pontuacao);
        round = telaBase(telinha, "continuar", fontPixel, fila_eventos, vitoria, false, pontuacao);


        if (!vitoria) round = false;
        quantRounds++;
    }

    al_destroy_mutex(dados.mutex);
    al_destroy_cond(dados.cond);
    al_destroy_mutex(dadosC.mutex);
    al_destroy_cond(dadosC.cond);

    destroyFila(filaDeTracos);
    al_destroy_font(font);
    al_destroy_font(fontMaior);
    al_destroy_font(fontPixel);

    al_destroy_bitmap(coracao);
    al_destroy_bitmap(logo);
    al_destroy_bitmap(livros);

    al_destroy_bitmap(canvas);
    al_destroy_event_queue(fila_eventos);
    al_destroy_timer(timer);
    al_destroy_display(tela);

    
    if (!cliente) {
      al_ustr_free(last_submitted);
      textbox_destroy(&box);
    }

    return 0;
}
