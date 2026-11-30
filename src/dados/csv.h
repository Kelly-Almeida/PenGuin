#ifndef CSVH
#define CSVH
#include <stdio.h>


typedef struct {
    const char* ingles;
    const char* traducao;
    const char* dica1;
    const char* dica2;
    const char* dica3;
}frase;

typedef struct {
    char* arena; // "Linguição" onde serão guardado os dados brutos
    frase* frases; // array paralelo onde serão guardados os ponteiros para os inícios de cada item
    int tamanho;
}deck;

deck* novo_deck(FILE *fptr, char dificuldade);
void destroy_deck(deck* d);

/****************** Placar de recordes *******************/
#define ARQUIVO_RECORDES "recordes.csv"   /* relativo à pasta de onde o jogo é executado */

typedef struct {
    char nome[256];
    int pontuacao;
} recorde;

/* Adiciona (nome, pontuacao) ao arquivo de recordes (que já está ordenado) e
 * reescreve o arquivo da maior para a menor pontuação. Cria o arquivo se não existir.
 * Formato:  nome;pontuacao   (primeira linha é o cabeçalho)
 * Retorna a posição (0 = primeiro lugar) em que a pontuação ficou, ou -1 em caso de erro. */
int salvar_pontuacao(const char *caminho, const char *nome, int pontuacao);

/* Lê até `max` recordes do arquivo (já ordenado) para `lista`.
 * Retorna quantos foram lidos (0 se o arquivo não existe). */
int ler_recordes(const char *caminho, recorde *lista, int max);

#endif
