#ifndef SOM_H
#define SOM_H

#include <stdbool.h>

/* Músicas do jogo (tocadas em stream, direto do arquivo) */
#define MUSICA_MENU     "./resources/audio/Safety.ogg"
#define MUSICA_VITORIA  "./resources/audio/38. Victory!.ogg"
#define MUSICA_DERROTA  "./resources/audio/39. Game Over.ogg"
#define MUSICA_JOGO  "./resources/audio/11. On to Grasstown.ogg"

/* Quantos efeitos sonoros (samples) podem tocar ao mesmo tempo */
#define SOM_MAX_EFEITOS 8

/* Liga o áudio. Se falhar (ex.: computador sem placa de som), o jogo continua mudo
 * e todas as outras funções daqui viram "não faz nada". */
bool som_init(void);

/* Toca uma música. loop = true repete para sempre; false toca uma vez só.
 * Se essa mesma música já estiver tocando, não reinicia (o menu não "pula" ao trocar de tela). */
void musica_tocar(const char *caminho, bool loop);

/* Para e libera a música atual (se houver). */
void musica_parar(void);

/* Para tudo e desliga o áudio. Chamar uma vez, no fim do main. */
void som_destroy(void);

#endif // SOM_H
