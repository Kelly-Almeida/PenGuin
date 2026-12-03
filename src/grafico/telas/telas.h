//
// Created by sants on 2026-11-27.
//

#ifndef TESTC_TELAS_H
#define TESTC_TELAS_H

void mensError(const char msg[]);

/* Retorna 0 = servidor, 1 = cliente, 2 = ver recordes, -1 = janela fechada. */
int menuEscolha(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_BITMAP *logo, const char *ip_host);

int telaDigitarIP(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_BITMAP *logo,
                  ALLEGRO_TIMER *blink, char *ip_out, size_t tam);

int telaNomeDupla(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_BITMAP *logo,
                  ALLEGRO_TIMER *blink, char *nome_out, size_t tam);

/* Placar depois do fim do jogo. Retorna false se a janela foi fechada. */
bool telaRecordes(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_BITMAP *logo, int posicao_atual);

/* Tela de vitória/derrota no fim de cada rodada. Com canvas != NULL mostra também o botão
 * do disquete, que salva o desenho (ampliado `escala` vezes) com o nome sugerido.
 * Retorna false se a janela foi fechada. */
bool telaBase(TELA telinha,char *btn ,ALLEGRO_FONT *font, ALLEGRO_EVENT_QUEUE *evento, bool vitoria, bool inicio, int pontuacao,
              ALLEGRO_BITMAP *canvas, float escala, const char *nome_sugerido);
void telaVitoria(TELA telinha, int pontuacao, ALLEGRO_FONT *font, ALLEGRO_FONT *fontP);
void telaDerrota(TELA telinha, int pontuacao, ALLEGRO_FONT *font, ALLEGRO_FONT *fontP);
#endif //TESTC_TELAS_H
