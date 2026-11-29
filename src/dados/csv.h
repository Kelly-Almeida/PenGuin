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
#define ARQUIVO_RECORDES "resources/recordes.csv"

/* Adiciona (nome, pontuacao) ao arquivo de recordes e reescreve o arquivo
 * ordenado da maior para a menor pontuação. Cria o arquivo se não existir.
 * Formato:  nome;pontuacao   (primeira linha é o cabeçalho)
 * Retorna 0 em caso de sucesso, -1 em caso de erro. */
int salvar_pontuacao(const char *caminho, const char *nome, int pontuacao);

#endif
