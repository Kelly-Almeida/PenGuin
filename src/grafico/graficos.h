//
// Created by sants on 2026-10-21.
//

#ifndef TESTC_GRAFICOS_H
#define TESTC_GRAFICOS_H

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

#include "../dados/csv.h"
#include "../conexao/chat/chat.h"

typedef struct TELA {
    int x, y;
}TELA;

typedef struct VEC {
    short x, y;
}VEC;

typedef struct COR_RGB {
    unsigned char r, g, b;
}COR_RGB;

struct INICIO {
    COR_RGB cor;
    short espessura;
};

struct FILA;

typedef struct TRACO {
    struct INICIO inicio;
    VEC *pontos;
    size_t tamanho;
    size_t capacidade;
}TRACO;

typedef struct COR {
    ALLEGRO_COLOR cor;
    float coordenadas[4];
}COR;

typedef struct FRAME {
    float largura;
    float altura;
    int total;
    int atual;
    int vel_ani;
    int contador;
    bool redesenhar;
}FRAME;

TRACO* criarTraco(COR_RGB cor, short espessura, VEC ponto);

void addPontos(TRACO* traco, VEC coordenada);
void desenharCirc(VEC ponto_inicial, VEC ponto, COR_RGB cor, float espessura);
void telaPrincipal(TELA telinha, ALLEGRO_FONT *font, deck *frases, int frase, bool cliente, int nivel);
void limparCanvas(ALLEGRO_BITMAP* canvas, COR_RGB cor,  ALLEGRO_DISPLAY* tela,struct FILA *filaDeTracos);

/* Abre a janela "Salvar como" do sistema e grava o canvas em PNG, ampliado `escala` vezes
 * (o canvas é desenhado em 1/4 do tamanho e esticado na tela). nome_sugerido: nome do
 * arquivo que já aparece na janela (a pasta inicial é a de Documentos do usuário).
 * Retorna true se salvou; false se o usuário cancelou ou deu erro. */
bool salvarCanvas(ALLEGRO_BITMAP *canvas, float escala, const char *nome_sugerido);
void chatzinho(CHATM *msg,TELA telinha, int y, ALLEGRO_FONT *font);


#endif //TESTC_GRAFICOS_H
