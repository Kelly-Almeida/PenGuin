#include <allegro5/allegro_primitives.h>
#include <allegro5/altime.h>
#include "../graficos.h"
#include "../../infraestrutura/text.h"
#include "../../dados/csv.h"
#include <stdlib.h>
#include "telas.h"

void mensError(const char msg[]) {
    perror(msg);
}

/* ---------- Estilo compartilhado das telas de menu ---------- */
#define VERDE_FUNDO   al_map_rgb(172, 225, 57)   /* mesmo verde do fundo e do botão da telaBase */
#define BRANCO        al_map_rgb(255, 255, 255)
#define BEGE          al_map_rgb(250, 168, 112)
#define LIMA          al_map_rgb(255, 255, 179)
#define VERDE_HOVER   al_map_rgb(205, 245, 110)  /* botão com o mouse em cima */
#define LARANJA_FUNDO   al_map_rgb(255, 255, 153)   /* mesmo verde do fundo e do botão da telaBase */
#define LARANJA_HOVER   al_map_rgb(255, 195, 97)  /* botão com o mouse em cima *define PRETO_TXT */ 
#define PRETO_TXT     al_map_rgb(0, 0, 0)     /* textos secundários */
#define VERDE_TXT     al_map_rgb(45, 70, 20)     /* textos secundários */
#define LARANJA_TXT     al_map_rgb(196, 121, 0)     /* textos secundários */

/* Carrega a PressStart2P no tamanho pedido; se falhar, usa a fonte embutida do Allegro. */
static ALLEGRO_FONT *fontePixel(int tamanho) {
    ALLEGRO_FONT *f = al_load_font("./resources/PressStart2P.ttf", tamanho, 0);
    return f ? f : al_create_builtin_font();
}

/* Botão no estilo da telaBase: borda preta de 3 px e miolo verde. */
static void desenharBotao(float x, float y, float w, float h, bool hover, ALLEGRO_COLOR cor_fundo, ALLEGRO_COLOR cor_hover) {
    al_draw_filled_rounded_rectangle(x, y, x + w, y + h, 15, 15, PRETO_TXT);
    al_draw_filled_rounded_rectangle(x + 3, y + 3, x + w - 3, y + h - 3, 15, 15,
                                     hover ? cor_hover : cor_fundo);
}

static bool dentro(float px, float py, float x, float y, float w, float h) {
    return px >= x && px <= x + w && py >= y && py <= y + h;
}

/* Fundo verde + logo no painel branco, no topo da tela. */
static void desenharFundoMenu(TELA telinha, ALLEGRO_BITMAP *logo) {
    const float lx = (telinha.x - 440) / 2.0f, ly = telinha.y * 0.08f;
    al_clear_to_color(VERDE_FUNDO);
    al_draw_filled_rounded_rectangle(50, 50, telinha.x - 50, telinha.y - 50, 10, 10, LIMA);

    al_draw_filled_rounded_rectangle(lx - 10, ly - 10, lx + 450, ly + 170, 10, 10, al_map_rgb(204, 82, 0));
    al_draw_filled_rounded_rectangle(lx, ly, lx + 440, ly + 160, 15, 15, al_map_rgba(255, 255, 255, 255));
    al_draw_scaled_bitmap(logo, 0, 0, 600, 220, lx, ly, 440, 160, 0);
}

/* Tela de escolha entre servidor e cliente (botões lado a lado).
 * Retorna 0 = servidor, 1 = cliente, 2 = ver recordes, -1 = janela fechada (sair). */
int menuEscolha(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_BITMAP *logo, const char *ip_host) {
    ALLEGRO_FONT *fTitulo = fontePixel(28);
    ALLEGRO_FONT *fBotao  = fontePixel(20);
    ALLEGRO_FONT *fPeq    = fontePixel(14);

    const float gap = 60, bh = 150;
    float bw = 480;
    if (bw > (telinha.x - 3 * gap) / 2) bw = (telinha.x - 3 * gap) / 2;   /* telas estreitas */

    const float total = 2 * bw + gap;
    const float bx[2] = { (telinha.x - total) / 2.0f, (telinha.x - total) / 2.0f + bw + gap };
    const float by = telinha.y * 0.5f;

    /* botão dos recordes: centralizado, abaixo da dica "Inicie o servidor antes do cliente" */
    const float rw = 360, rh = 70;
    const float rx = (telinha.x - rw) / 2.0f, ry = by + bh + 90;

    const char *rotulos[2] = { "Servidor (Adivinhar)", "Cliente (Desenhar)" };
    char sub[2][64];
    snprintf(sub[0], sizeof(sub[0]), "Seu IP: %s", ip_host);
    snprintf(sub[1], sizeof(sub[1]), "Digite o IP do host");

    int hover = -1, resultado = -1;
    bool redesenhar = true;

    ALLEGRO_BITMAP *abim = al_load_bitmap("resources/abim.png");
    FRAME abim_frame;
    if (!abim) {al_destroy_bitmap(abim);
    }else {
        //abim_frame = {400, 400, 10, 1, 10, 0, true};
        abim_frame.total = 13;
        abim_frame.largura = al_get_bitmap_width(abim)/13;
        abim_frame.altura = al_get_bitmap_height(abim);
        abim_frame.atual = 0;
        abim_frame.vel_ani = 8;
        abim_frame.contador = 0;
    }

    ALLEGRO_BITMAP *saguim = al_load_bitmap("resources/saguim.png");
    FRAME saguim_frame;
    if (!saguim) {
        al_destroy_bitmap(saguim);
    }else {
        saguim_frame.total = 13;
        saguim_frame.largura = al_get_bitmap_width(saguim)/13;
        saguim_frame.altura = al_get_bitmap_height(saguim);
        saguim_frame.atual = 0;
        saguim_frame.vel_ani = 10;
        saguim_frame.contador = 0;
    }

    while (true) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(fila, &ev);

        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            resultado = -1;
            break;
        }
        else if (ev.type == ALLEGRO_EVENT_TIMER) {
            redesenhar = true;
            if (al_get_timer_speed(ev.timer.source) < 0.5) {
                abim_frame.contador++;
                if (abim_frame.contador >= abim_frame.vel_ani) {
                    abim_frame.contador = 0;
                    abim_frame.atual = (abim_frame.atual + 1) % abim_frame.total;
                }

                saguim_frame.contador++;
                if (saguim_frame.contador >= saguim_frame.vel_ani) {
                    saguim_frame.contador = 0;
                    saguim_frame.atual = (saguim_frame.atual + 1) % saguim_frame.total;
                }
            }
        }
        else if (ev.type == ALLEGRO_EVENT_MOUSE_AXES || ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
            hover = -1;
            for (int i = 0; i < 2; i++)
                if (dentro(ev.mouse.x, ev.mouse.y, bx[i], by, bw, bh)) hover = i;
            if (dentro(ev.mouse.x, ev.mouse.y, rx, ry, rw, rh)) hover = 2;   /* Recordes */

            if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && ev.mouse.button == 1 && hover != -1) {
                resultado = hover;
                break;
            }
        }

        if (redesenhar && al_is_event_queue_empty(fila)) {
            redesenhar = false;
            desenharFundoMenu(telinha, logo);

            al_draw_text(fTitulo, al_map_rgb(255, 255, 255), telinha.x / 2.0f+2, by - 80+2,
                        ALLEGRO_ALIGN_CENTRE, "Como você quer jogar?");
            al_draw_text(fTitulo, al_map_rgb(230, 107, 28), telinha.x / 2.0f, by - 80,
                         ALLEGRO_ALIGN_CENTRE, "Como você quer jogar?");

            const int altB = al_get_font_line_height(fBotao);
            const int altP = al_get_font_line_height(fPeq);
            const float espaco = 20;   /* entre o rótulo e a linha de baixo */
            for (int i = 0; i < 2; i++) {
                desenharBotao(bx[i], by, bw, bh, hover == i, 
                              LIMA,
                              i == 0 ? LARANJA_HOVER : VERDE_HOVER);
                float cx = bx[i] + bw / 2;
                float topo = by + (bh - altB - espaco - altP) / 2;
                al_draw_text(fBotao, PRETO_TXT, cx, topo, ALLEGRO_ALIGN_CENTRE, rotulos[i]);
                al_draw_text(fPeq, i == 0 ? LARANJA_TXT : VERDE_TXT, cx, topo + altB + espaco, ALLEGRO_ALIGN_CENTRE, sub[i]);
            }

            al_draw_text(fPeq, VERDE_TXT, telinha.x / 2.0f, by + bh + 40,
                         ALLEGRO_ALIGN_CENTRE, "Inicie o servidor antes do cliente");

            desenharBotao(rx, ry, rw, rh, hover == 2, VERDE_FUNDO, VERDE_HOVER);
            al_draw_text(fBotao, PRETO_TXT, telinha.x / 2.0f, ry + (rh - altB) / 2,
                         ALLEGRO_ALIGN_CENTRE, "Recordes");

            if (abim) {
                float corte_x = abim_frame.atual * abim_frame.largura;
                al_draw_scaled_bitmap(
                    abim,
                    corte_x,0,
                    abim_frame.largura, abim_frame.altura,
                    100, 350,
                    400, 400,
                    0
                );
            }

            if (saguim) {
                float corte_x = saguim_frame.atual * saguim_frame.largura;
                al_draw_scaled_bitmap(
                    saguim,
                    corte_x,0,
                    saguim_frame.largura, saguim_frame.altura,
                    1300, 350,
                    400, 400,
                    0
                );
            }
            al_flip_display();
        }



    }

    if (abim) al_destroy_bitmap(abim);
    if (saguim) al_destroy_bitmap(saguim);
    al_destroy_font(fTitulo);
    al_destroy_font(fBotao);
    al_destroy_font(fPeq);
    return resultado;
}

/* Confere se o texto é um IPv4 no formato a.b.c.d (cada parte de 0 a 255). */
static bool ipValido(const char *s) {
    int a, b, c, d;
    char resto;
    if (sscanf(s, "%d.%d.%d.%d%c", &a, &b, &c, &d, &resto) != 4) return false;
    return a >= 0 && a <= 255 && b >= 0 && b <= 255 &&
           c >= 0 && c <= 255 && d >= 0 && d <= 255;
}

/* Configuração de uma tela de digitar texto (IP, nome da dupla...). */
typedef struct {
    const char *titulo, *subtitulo, *botao, *dica;
    int max_chars;
    bool (*aceita)(int ch);   /* quais caracteres imprimíveis podem ser digitados */
    /* Valida o texto digitado; grava o resultado em out e retorna NULL,
     * ou retorna a mensagem de erro para mostrar na tela. */
    const char *(*validar)(const char *digitado, char *out, size_t tam);
} TelaEntrada;

/* Tela genérica de entrada de texto, no mesmo estilo dos menus.
 * Retorna 1 = confirmado (resultado em out), 0 = voltar (Esc), -1 = janela fechada. */
static int telaEntradaTexto(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_BITMAP *logo,
                            ALLEGRO_TIMER *blink, const TelaEntrada *cfg, char *out, size_t tam) {
    ALLEGRO_FONT *fTitulo = fontePixel(28);
    ALLEGRO_FONT *fTexto  = fontePixel(24);   /* texto da caixa e do botão */
    ALLEGRO_FONT *fPeq    = fontePixel(14);

    const float bw = 560, caixa_h = 80, botao_h = 90;
    const float bx = (telinha.x - bw) / 2;
    const float caixa_y = telinha.y * 0.5f;
    const float botao_y = caixa_y + caixa_h + 30;

    TextBox caixa;
    textbox_init(&caixa, bx, caixa_y, bw, caixa_h, cfg->max_chars);
    caixa.bg = al_map_rgb(255, 255, 255);
    caixa.fg = PRETO_TXT;
    caixa.borda = PRETO_TXT;
    caixa.borda_foco = al_map_rgb(60, 110, 20);
    caixa.espessura_borda = 3;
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
            hover = dentro(ev.mouse.x, ev.mouse.y, bx, botao_y, bw, botao_h);
            if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && ev.mouse.button == 1) {
                caixa.focused = point_in(&caixa, ev.mouse.x, ev.mouse.y);
                if (caixa.focused) textbox_click(&caixa, fTexto, ev.mouse.x);
                if (hover) confirmar = true;
            }
        }
        else if (ev.type == ALLEGRO_EVENT_KEY_CHAR) {
            if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                resultado = 0;
                break;
            }
            /* teclas de controle (setas, backspace...) sempre passam; o resto passa pelo filtro */
            int ch = ev.keyboard.unichar;
            bool imprimivel = ch >= 32 && ch != 127;
            if (caixa.focused && (!imprimivel || cfg->aceita(ch))) {
                if (textbox_key_char(&caixa, fTexto, &ev.keyboard)) confirmar = true;
            }
            cursor_visivel = true;
            al_set_timer_count(blink, 0);
            erro = NULL;
        }

        if (confirmar) {
            char digitado[128];
            al_ustr_to_buffer(caixa.text, digitado, sizeof(digitado));
            erro = cfg->validar(digitado, out, tam);
            if (erro == NULL) {
                resultado = 1;
                break;
            }
        }

        if (redesenhar && al_is_event_queue_empty(fila)) {
            redesenhar = false;
            desenharFundoMenu(telinha, logo);

            al_draw_text(fTitulo, PRETO_TXT, telinha.x / 2.0f, caixa_y - 100,
                         ALLEGRO_ALIGN_CENTRE, cfg->titulo);
            if (cfg->subtitulo)
                al_draw_text(fPeq, VERDE_TXT, telinha.x / 2.0f, caixa_y - 45,
                             ALLEGRO_ALIGN_CENTRE, cfg->subtitulo);

            textbox_draw(&caixa, fTexto, cursor_visivel);

            desenharBotao(bx, botao_y, bw, botao_h, hover, VERDE_FUNDO, VERDE_HOVER);
            al_draw_text(fTexto, PRETO_TXT, telinha.x / 2.0f,
                         botao_y + (botao_h - al_get_font_line_height(fTexto)) / 2,
                         ALLEGRO_ALIGN_CENTRE, cfg->botao);

            if (erro)
                al_draw_text(fPeq, al_map_rgb(190, 20, 20), telinha.x / 2.0f, botao_y + botao_h + 30,
                             ALLEGRO_ALIGN_CENTRE, erro);
            al_draw_text(fPeq, VERDE_TXT, telinha.x / 2.0f, botao_y + botao_h + 70,
                         ALLEGRO_ALIGN_CENTRE, cfg->dica);

            al_flip_display();
        }
    }

    textbox_destroy(&caixa);
    al_destroy_font(fTitulo);
    al_destroy_font(fTexto);
    al_destroy_font(fPeq);
    return resultado;
}

/* ---------- Tela do IP (cliente) ---------- */

static bool aceitaIP(int ch) {
    return (ch >= '0' && ch <= '9') || ch == '.';
}

static const char *validarIP(const char *digitado, char *out, size_t tam) {
    if (digitado[0] == '\0') digitado = "127.0.0.1";   /* vazio = mesmo computador */
    else if (!ipValido(digitado)) return "IP inválido! Use o formato 192.168.0.1";
    snprintf(out, tam, "%s", digitado);
    return NULL;
}

/* Tela onde o cliente digita o IP do servidor.
 * Retorna 1 = IP confirmado (gravado em ip_out), 0 = voltar ao menu, -1 = janela fechada. */
int telaDigitarIP(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_BITMAP *logo,
                  ALLEGRO_TIMER *blink, char *ip_out, size_t tam) {
    const TelaEntrada cfg = {
        .titulo    = "Digite o IP do servidor",
        .subtitulo = "(deixe vazio para jogar no mesmo computador)",
        .botao     = "Conectar",
        .dica      = "Enter para conectar - Esc para voltar",
        .max_chars = 15,                  /* "255.255.255.255" */
        .aceita    = aceitaIP,
        .validar   = validarIP,
    };
    return telaEntradaTexto(telinha, fila, logo, blink, &cfg, ip_out, tam);
}

/* ---------- Tela do nome da dupla (servidor) ---------- */

/* Vírgula, ponto e vírgula e aspas quebrariam as colunas do .csv de recordes. */
static bool aceitaNome(int ch) {
    return ch != ',' && ch != ';' && ch != '"';
}

static const char *validarNome(const char *digitado, char *out, size_t tam) {
    /* tira espaços do começo e do fim */
    while (*digitado == ' ') digitado++;
    size_t n = strlen(digitado);
    while (n > 0 && digitado[n - 1] == ' ') n--;

    if (n == 0) return "Digite o nome da dupla!";
    if (n >= tam) n = tam - 1;
    memcpy(out, digitado, n);
    out[n] = '\0';
    return NULL;
}

/* Tela onde o servidor digita o nome da dupla (para o placar de recordes).
 * Retorna 1 = nome confirmado (gravado em nome_out), 0 = voltar ao menu, -1 = janela fechada. */
int telaNomeDupla(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_BITMAP *logo,
                  ALLEGRO_TIMER *blink, char *nome_out, size_t tam) {
    const TelaEntrada cfg = {
        .titulo    = "Digite o nome da dupla",
        .subtitulo = "(vai aparecer no placar de recordes)",
        .botao     = "Continuar",
        .dica      = "Enter para continuar - Esc para voltar",
        .max_chars = 20,                  /* cabe na caixa com a fonte pixel 24 */
        .aceita    = aceitaNome,
        .validar   = validarNome,
    };
    return telaEntradaTexto(telinha, fila, logo, blink, &cfg, nome_out, tam);
}

/* Desenha a telaBase inteira sobre `fundo` (cópia da tela do jogo tirada ao abrir).
 * Separado para poder redesenhar depois da janela "Salvar como" e no hover do disquete. */
static void desenharTelaBase(TELA telinha, ALLEGRO_BITMAP *fundo, char *btn, ALLEGRO_FONT *font,
                             ALLEGRO_FONT *fontP, ALLEGRO_FONT *fontPm, ALLEGRO_FONT *fontAviso,
                             bool vitoria, bool inicio, int pontuacao,
                             ALLEGRO_BITMAP *disquete, bool hover_disq, int estado_salvo) {
    if (fundo) al_draw_bitmap(fundo, 0, 0, 0);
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

    if (vitoria && !inicio)  telaVitoria(telinha, pontuacao, fontP, fontPm);
    else if (!inicio) telaDerrota(telinha, pontuacao, fontP, fontPm);

    /* botão do disquete, à direita do botão principal */
    if (disquete) {
        const float dx = telinha.x/2 + 230, dy = telinha.y/2 + 146, lado = 108;
        desenharBotao(dx, dy, lado, lado, hover_disq, VERDE_FUNDO, VERDE_HOVER);
        const float m = 14;   /* margem do ícone dentro do botão */
        al_draw_scaled_bitmap(disquete, 0, 0, al_get_bitmap_width(disquete), al_get_bitmap_height(disquete),
                              dx + m, dy + m, lado - 2*m, lado - 2*m, 0);
        const char *aviso = estado_salvo == 1 ? "Salvo!" : estado_salvo == -1 ? "Não salvou" : "Salvar desenho";
        al_draw_text(fontAviso, PRETO_TXT, dx + lado/2, dy + lado + 12, ALLEGRO_ALIGN_CENTRE, aviso);
    }
}

bool telaBase(TELA telinha,char *btn ,ALLEGRO_FONT *font, ALLEGRO_EVENT_QUEUE *fila_eventos, bool vitoria, bool inicio, int pontuacao,
              ALLEGRO_BITMAP *canvas, float escala, const char *nome_sugerido) {

    ALLEGRO_FONT *fontP = al_load_font("./resources/PressStart2P.ttf", 80, 0);
    ALLEGRO_FONT *fontPm = al_load_font("./resources/PressStart2P.ttf", 45, 0);
    if (!fontP || !fontPm) {
        if (fontP) al_destroy_font(fontP);
        if (fontPm) al_destroy_font(fontPm);
        return true;
    }
    ALLEGRO_FONT *fontAviso = fontePixel(12);

    /* O disquete só aparece se há um desenho para salvar e a imagem do ícone carregou. */
    ALLEGRO_BITMAP *disquete = canvas ? al_load_bitmap("./resources/floppy_disk.png") : NULL;

    /* Cópia da tela do jogo: depois de al_flip_display o conteúdo do backbuffer não é
     * garantido, então para redesenhar (hover, volta do "Salvar como") parte desta cópia. */
    ALLEGRO_BITMAP *fundo = al_clone_bitmap(al_get_backbuffer(al_get_current_display()));

    bool hover_disq = false;
    int estado_salvo = 0;   /* 0 = ainda não tentou, 1 = salvou, -1 = cancelou/erro */
    const float dx = telinha.x/2 + 230, dy = telinha.y/2 + 146, lado = 108;

    desenharTelaBase(telinha, fundo, btn, font, fontP, fontPm, fontAviso, vitoria, inicio, pontuacao,
                     disquete, hover_disq, estado_salvo);
    al_flip_display();

    bool sair = false;
    ALLEGRO_EVENT evento;
    VEC ponto;
    bool resp = true;

    while (!sair) {
        al_wait_for_event(fila_eventos, &evento);
        bool redesenhar = false;

        if (evento.type == ALLEGRO_EVENT_MOUSE_AXES && disquete) {
            bool h = dentro(evento.mouse.x, evento.mouse.y, dx, dy, lado, lado);
            if (h != hover_disq) { hover_disq = h; redesenhar = true; }
        }
        else if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
            if (evento.mouse.button == 1) {
                ponto.x = evento.mouse.x;
                ponto.y = evento.mouse.y;

                if (disquete && dentro(ponto.x, ponto.y, dx, dy, lado, lado)) {
                    /* abre o "Salvar como" (bloqueia até fechar) */
                    estado_salvo = salvarCanvas(canvas, escala, nome_sugerido) ? 1 : -1;
                    hover_disq = false;
                    redesenhar = true;   /* a janela do sistema pode ter apagado a tela */
                }
                else if (ponto.x >= telinha.x/2 - 154 && ponto.y >= (telinha.y/2) + 146 &&
                    ponto.x <= (telinha.x/2) + 154 && ponto.y <= (telinha.y/2) + 254) {
                    sair = true;
                    }
            }
        }
        else if (evento.type == ALLEGRO_EVENT_DISPLAY_EXPOSE) {
            redesenhar = true;
        }
        else if (evento.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            sair = true;
            resp = false;
        }

        if (redesenhar && !sair) {
            desenharTelaBase(telinha, fundo, btn, font, fontP, fontPm, fontAviso, vitoria, inicio, pontuacao,
                             disquete, hover_disq, estado_salvo);
            al_flip_display();
        }
    }

    if (fundo) al_destroy_bitmap(fundo);
    if (disquete) al_destroy_bitmap(disquete);
    al_destroy_font(fontAviso);
    al_destroy_font(fontP);
    al_destroy_font(fontPm);

    return resp;
}

void telaVitoria(TELA telinha, int pontuacao, ALLEGRO_FONT *font, ALLEGRO_FONT *fontP) {

    char pontuacaoChar[16];
    snprintf(pontuacaoChar, sizeof(pontuacaoChar), "%d", pontuacao);

    al_draw_text(fontP, al_map_rgb(0,0,0), telinha.x/4 + 110, (telinha.y/4) + 130, 0, "Pontuação total: ");
    al_draw_text(font, al_map_rgb(0,0,0), telinha.x/2, (telinha.y/4) + 230, ALLEGRO_ALIGN_CENTRE, pontuacaoChar);
    al_draw_text(font,al_map_rgb(0,0, 0) , telinha.x/2 - 270, (telinha.y/4) , 0, "Vitória");

}

void telaDerrota(TELA telinha, int pontuacao, ALLEGRO_FONT *font, ALLEGRO_FONT *fontP) {

    char pontuacaoChar[16];
    snprintf(pontuacaoChar, sizeof(pontuacaoChar), "%d", pontuacao);

    al_draw_text(fontP, al_map_rgb(0,0,0), telinha.x/4 + 110, (telinha.y/4) + 130, 0, "Pontuação total: ");
    al_draw_text(font, al_map_rgb(0,0,0), telinha.x/2, (telinha.y/4) + 230, ALLEGRO_ALIGN_CENTRE, pontuacaoChar);
    al_draw_text(font,al_map_rgb(0,0, 0) , telinha.x/2 - 270, (telinha.y/4) , 0, "Derrota");
}

/* ---------- Tela de recordes (depois do fim do jogo) ---------- */

/* Mostra o placar lido de ARQUIVO_RECORDES, com a linha da partida atual destacada.
 * posicao_atual: posição retornada por salvar_pontuacao (0 = 1º lugar), ou -1 se não salvou.
 * Retorna true para voltar ao menu, false se a janela foi fechada. */
bool telaRecordes(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_BITMAP *logo, int posicao_atual) {
    ALLEGRO_FONT *fTitulo = fontePixel(32);
    ALLEGRO_FONT *fLinha  = fontePixel(18);
    ALLEGRO_FONT *fPeq    = fontePixel(14);

    /* ---- layout: logo no topo, título, painel com as linhas, botão embaixo ---- */
    const float logo_fim = telinha.y * 0.08f + 160;
    const float titulo_y = logo_fim + 30;
    const float pw = 680, px = (telinha.x - pw) / 2;
    const float painel_y = titulo_y + al_get_font_line_height(fTitulo) + 50;
    const float linha_h = 40, pad = 20;
    const float bw = 480, bh = 80;
    const float bx = (telinha.x - bw) / 2, by = telinha.y - bh - 40;

    /* quantas linhas cabem entre o painel e o botão (no máximo 10) */
    int cabem = (int)((by - 30 - painel_y - 2 * pad) / linha_h);
    if (cabem > 10) cabem = 10;
    if (cabem < 1) cabem = 1;

    /* lê o suficiente para mostrar o top e, se precisar, a linha da partida atual */
    int ler = cabem;
    if (posicao_atual + 1 > ler) ler = posicao_atual + 1;
    recorde *lista = malloc(sizeof(recorde) * ler);
    int quant = lista ? ler_recordes(ARQUIVO_RECORDES, lista, ler) : 0;
    int mostrar = quant < cabem ? quant : cabem;
    bool atual_fora = posicao_atual >= mostrar && posicao_atual < quant;   /* abaixo do top */

    const float painel_h = 2 * pad + linha_h * (mostrar > 0 ? mostrar : 1) + (atual_fora ? linha_h : 0);

    bool hover = false, redesenhar = true, resultado = true;

    while (true) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(fila, &ev);

        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            resultado = false;
            break;
        }
        else if (ev.type == ALLEGRO_EVENT_TIMER) {
            redesenhar = true;
        }
        else if (ev.type == ALLEGRO_EVENT_MOUSE_AXES || ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
            hover = dentro(ev.mouse.x, ev.mouse.y, bx, by, bw, bh);
            if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && ev.mouse.button == 1 && hover) break;
        }
        else if (ev.type == ALLEGRO_EVENT_KEY_DOWN &&
                 (ev.keyboard.keycode == ALLEGRO_KEY_ENTER || ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE)) {
            break;
        }

        if (redesenhar && al_is_event_queue_empty(fila)) {
            redesenhar = false;
            desenharFundoMenu(telinha, logo);

            al_draw_text(fTitulo, PRETO_TXT, telinha.x / 2.0f, titulo_y, ALLEGRO_ALIGN_CENTRE, "Recordes");
            if (posicao_atual >= 0) {
                char sub[64];
                snprintf(sub, sizeof(sub), "Vocês ficaram em %d lugar!", posicao_atual + 1);
                al_draw_text(fPeq, VERDE_TXT, telinha.x / 2.0f, titulo_y + al_get_font_line_height(fTitulo) + 15,
                             ALLEGRO_ALIGN_CENTRE, sub);
            }

            /* painel branco com borda preta */
            al_draw_filled_rounded_rectangle(px, painel_y, px + pw, painel_y + painel_h, 15, 15, PRETO_TXT);
            al_draw_filled_rounded_rectangle(px + 3, painel_y + 3, px + pw - 3, painel_y + painel_h - 3, 15, 15,
                                             al_map_rgb(255, 255, 255));

            const float off = (linha_h - al_get_font_line_height(fLinha)) / 2;   /* centraliza o texto na linha */

            if (quant == 0) {
                al_draw_text(fLinha, VERDE_TXT, telinha.x / 2.0f, painel_y + pad + off,
                             ALLEGRO_ALIGN_CENTRE, "Nenhum recorde ainda");
            }

            for (int k = 0; k < mostrar + (atual_fora ? 1 : 0); k++) {
                int i = (k < mostrar) ? k : posicao_atual;   /* última linha extra = partida atual */
                float y = painel_y + pad + k * linha_h;

                if (i == posicao_atual)   /* destaca a partida que acabou de terminar */
                    al_draw_filled_rectangle(px + 10, y, px + pw - 10, y + linha_h, VERDE_HOVER);

                char pos[16], pts[16];
                snprintf(pos, sizeof(pos), "%d.", i + 1);
                snprintf(pts, sizeof(pts), "%d", lista[i].pontuacao);

                al_draw_text(fLinha, PRETO_TXT, px + 30, y + off, 0, pos);

                /* recorta o nome para não invadir a coluna da pontuação */
                int cx, cy, cw, ch;
                al_get_clipping_rectangle(&cx, &cy, &cw, &ch);
                al_set_clipping_rectangle(px + 110, y, pw - 110 - 160, linha_h);
                al_draw_text(fLinha, PRETO_TXT, px + 110, y + off, 0, lista[i].nome);
                al_set_clipping_rectangle(cx, cy, cw, ch);

                al_draw_text(fLinha, PRETO_TXT, px + pw - 30, y + off, ALLEGRO_ALIGN_RIGHT, pts);
            }

            desenharBotao(bx, by, bw, bh, hover, VERDE_FUNDO, VERDE_HOVER);
            al_draw_text(fLinha, PRETO_TXT, telinha.x / 2.0f, by + (bh - al_get_font_line_height(fLinha)) / 2,
                         ALLEGRO_ALIGN_CENTRE, "Voltar ao menu");

            al_flip_display();
        }
    }

    free(lista);
    al_destroy_font(fTitulo);
    al_destroy_font(fLinha);
    al_destroy_font(fPeq);
    return resultado;
}
