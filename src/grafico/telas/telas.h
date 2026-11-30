//
// Created by sants on 2026-11-27.
//

#ifndef TESTC_TELAS_H
#define TESTC_TELAS_H

void mensError(const char msg[]);

int menuEscolha(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_BITMAP *logo, const char *ip_host);

int telaDigitarIP(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_BITMAP *logo,
                  ALLEGRO_TIMER *blink, char *ip_out, size_t tam);

int telaNomeDupla(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_BITMAP *logo,
                  ALLEGRO_TIMER *blink, char *nome_out, size_t tam);

/* Placar depois do fim do jogo. Retorna false se a janela foi fechada. */
bool telaRecordes(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_BITMAP *logo, int posicao_atual);

bool telaBase(TELA telinha,char *btn ,ALLEGRO_FONT *font, ALLEGRO_EVENT_QUEUE *evento, bool vitoria, bool inicio, int pontuacao);
void telaVitoria(TELA telinha, int pontuacao, ALLEGRO_FONT *font, ALLEGRO_FONT *fontP);
void telaDerrota(TELA telinha, int pontuacao, ALLEGRO_FONT *font, ALLEGRO_FONT *fontP);
bool menuT(TELA telinha, ALLEGRO_EVENT_QUEUE *fila_eventos ,ALLEGRO_FONT *font);
#endif //TESTC_TELAS_H
