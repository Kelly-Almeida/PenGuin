//
// Created by sants on 2026-11-27.
//

#ifndef TESTC_TELAS_H
#define TESTC_TELAS_H

void mensError(const char msg[]);

int menuEscolha(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_FONT *font,
                       ALLEGRO_FONT *fontMaior, ALLEGRO_BITMAP *logo, const char *ip_host);

int telaDigitarIP(TELA telinha, ALLEGRO_EVENT_QUEUE *fila, ALLEGRO_FONT *font,
                         ALLEGRO_FONT *fontMaior, ALLEGRO_TIMER *blink,
                         char *ip_out, size_t tam);

bool telaBase(TELA telinha,char *btn ,ALLEGRO_FONT *font, ALLEGRO_EVENT_QUEUE *evento, bool vitoria, bool inicio, int pontuacao);
void telaVitoria(TELA telinha, int pontuacao, ALLEGRO_FONT *font, ALLEGRO_FONT *fontP);
void telaDerrota(TELA telinha, int pontuacao, ALLEGRO_FONT *font, ALLEGRO_FONT *fontP);
#endif //TESTC_TELAS_H
