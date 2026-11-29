#include <allegro5/allegro_primitives.h>
#include <allegro5/altime.h>
#include "../graficos.h"
#include "../../infraestrutura/text.h"
#include "telas.h"

void mensError(const char msg[]) {
    perror(msg);
}

/* Tela de escolha entre servidor e cliente.
 * Retorna 0 = servidor, 1 = cliente, -1 = janela fechada (sair). */
int menuEscolha(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_FONT *font,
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
int telaDigitarIP(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_FONT *font,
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

bool telaBase(TELA telinha,char *btn ,ALLEGRO_FONT *font, ALLEGRO_EVENT_QUEUE *fila_eventos, bool vitoria, bool inicio, int pontuacao) {

    al_draw_filled_rectangle(0, 0, telinha.x, telinha.y, al_map_rgba(0, 0, 0, 50));
    al_draw_filled_rounded_rectangle((telinha.x/2) - 500, (telinha.y/2) - 350, (telinha.x/2) + 500, (telinha.y/2) + 350, 15, 15, al_map_rgb(255, 255, 255));

    int cord[4] = {telinha.x/2 - 190, (telinha.y/2) + 146, (telinha.x/2) + 200, (telinha.y/2) + 254};
    al_draw_filled_rounded_rectangle(cord[0], cord[1], cord[2], cord[3], 15, 15, al_map_rgb(0, 0, 0));
    al_draw_filled_rounded_rectangle(cord[0] + 3, cord[1] + 3, cord[2] - 3, cord[3] - 3, 15, 15, al_map_rgb(172, 225, 57));

    if (strcmp(btn, "continuar") == 0) {
        al_draw_text(font, al_map_rgb(0, 0, 0), telinha.x/2 - 170, (telinha.y/2) + 180, 0, btn);
    }else {
        al_draw_text(font, al_map_rgb(0, 0, 0), telinha.x/2 -130, (telinha.y/2) + 180, 0, btn);
    }

    ALLEGRO_FONT *fontP = al_load_font("./resources/PressStart2P.ttf", 80, 0);
    ALLEGRO_FONT *fontPm = al_load_font("./resources/PressStart2P.ttf", 45, 0);
    if (!fontP || !fontPm) {
        if (!fontP)al_destroy_font(fontP);
        if (!fontPm) al_destroy_font(fontPm);
        return true;
    }


    if (vitoria && !inicio)  telaVitoria(telinha, pontuacao, fontP, fontPm);
    else if (!inicio) telaDerrota(telinha, pontuacao, fontP, fontPm);

    al_flip_display();

    bool sair = false;
    ALLEGRO_EVENT evento;
    VEC ponto;
    bool resp = true;

    while (!sair) {
        al_wait_for_event(fila_eventos, &evento);

        if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
            if (evento.mouse.button == 1) {
                ponto.x = evento.mouse.x;
                ponto.y = evento.mouse.y;

                if (ponto.x >= telinha.x/2 - 154 && ponto.y >= (telinha.y/2) + 146 &&
                    ponto.x <= (telinha.x/2) + 154 && ponto.y <= (telinha.y/2) + 254) {
                    sair = true;
                    }
            }
        }
        else if (evento.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            sair = true;
            resp = false;
        }
    }

    al_destroy_font(fontP);
    al_destroy_font(fontPm);

    return resp;
}

void telaVitoria(TELA telinha, int pontuacao, ALLEGRO_FONT *font, ALLEGRO_FONT *fontP) {

    int tam = 0;
    float mult = 2.0;
    char pontuacaoChar[40];
    snprintf(pontuacaoChar, sizeof(pontuacaoChar), "%d", pontuacao);

    if (pontuacao != 0){
        tam = sizeof(pontuacaoChar);
    }

    if (pontuacao >= 1000) mult = 2.5;

    al_draw_text(fontP, al_map_rgb(0,0,0), telinha.x/4 + 110, (telinha.y/4) + 130, 0, "Pontuação total: ");
    al_draw_text(font, al_map_rgb(0,0,0), telinha.x/2 - 50 - (tam*mult), (telinha.y/4) + 230, 0, pontuacaoChar);
    al_draw_text(font,al_map_rgb(0,0, 0) , telinha.x/2 - 270, (telinha.y/4) , 0, "Vitória");

}

void telaDerrota(TELA telinha, int pontuacao, ALLEGRO_FONT *font, ALLEGRO_FONT *fontP) {

    int tam = 0;
    int mult = 15;
    char pontuacaoChar[5];
    snprintf(pontuacaoChar, sizeof(pontuacaoChar), "%d", pontuacao);

    if (pontuacao != 0){
        tam = sizeof(pontuacaoChar);
    }

    if (pontuacao >= 1000) mult = 20;
    al_draw_text(fontP, al_map_rgb(0,0,0), telinha.x/4 + 110, (telinha.y/4) + 130, 0, "Pontuação total: ");
    al_draw_text(font, al_map_rgb(0,0,0), telinha.x/2 - 50 - (tam*mult), (telinha.y/4) + 230, 0, pontuacaoChar);
    al_draw_text(font,al_map_rgb(0,0, 0) , telinha.x/2 - 270, (telinha.y/4) , 0, "Derrota");
}
