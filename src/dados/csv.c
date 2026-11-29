#include "csv.h"
#include "stdio.h"
#include "stdlib.h"
#include <string.h>

deck* novo_deck(FILE *fptr, char dificuldade){
  deck *d = malloc(sizeof(deck));

  size_t temp_size = 1000;
  char *temp = malloc(sizeof(char) * temp_size);

  // pulando o cabeçalho e as dificuldades menores.
  // inicio guarda a posição ANTES de cada leitura, então ao sair do laço
  // ele aponta para o começo da linha que está em temp.
  long int inicio = ftell(fptr); /*erro*/
  char *flag = fgets(temp, temp_size, fptr);
  while (flag != NULL && temp[0] != dificuldade) {
    inicio = ftell(fptr);
    flag = fgets(temp, temp_size, fptr);
  }

  // Primeira leitura: contando caracteres e quantidade de linhas.
  int num_linhas = 0;
  int total = 0;
  while (flag != NULL && temp[0] == dificuldade) {
    int j = 0;
    while (temp[j] != '\0') {
      j++;
    }
    total += j;
    num_linhas++;
    flag = fgets(temp, temp_size, fptr);
  }

  //printf("total: %d\n", total);
  d->arena = malloc(sizeof(char) * total);
  d->frases = malloc(sizeof(frase) * num_linhas);
  d->tamanho = num_linhas;

  // rebobinando para o início dos dados
  fseek(fptr, inicio, SEEK_SET);

  char *indice_arena = d->arena; // cabeça de escrita, indicando o próximo espaço vazio.
  for (int t = 0; t < num_linhas; t++) {
    fgets(temp, temp_size, fptr);
    char *linha = temp + 2; // ignorando a dificuldade e seu delimitador

    frase *f = &d->frases[t];
    const char **campos[] = { &f->ingles, &f->traducao, &f->dica1, &f->dica2, &f->dica3 };

    int i = 0;
    for (int c = 0; c < 5; c++) {
      *campos[c] = indice_arena + i;
      while (linha[i] != ';' && linha[i] != '\n' && linha[i] != '\r' && linha[i] != '\0') {
        indice_arena[i] = linha[i];
        i++;
      }
      indice_arena[i] = '\0';
      i++;
    }
    indice_arena = indice_arena + i;
  }

  free(temp);

  return d;
}

void destroy_deck(deck* d){
  free(d->arena);
  free(d->frases);
  free(d);
  return;
}

/****************** Placar de recordes *******************/

typedef struct {
  char nome[256];   // mesmo tamanho do buffer de leitura da linha
  int pontuacao;
  int ordem;        // posição de chegada, para desempatar (quem fez primeiro fica na frente)
} recorde;

static int comparar_recordes(const void *a, const void *b) {
  const recorde *ra = a, *rb = b;
  if (ra->pontuacao != rb->pontuacao)
    return (rb->pontuacao > ra->pontuacao) - (rb->pontuacao < ra->pontuacao);  // maior primeiro
  return ra->ordem - rb->ordem;
}

int salvar_pontuacao(const char *caminho, const char *nome, int pontuacao) {
  int capacidade = 16, quant = 0;
  recorde *lista = malloc(sizeof(recorde) * capacidade);
  if (!lista) return -1;

  // 1) lê os recordes que já existem (se o arquivo ainda não existe, começa vazio)
  FILE *f = fopen(caminho, "r");
  if (f) {
    char linha[256];
    while (fgets(linha, sizeof(linha), f)) {
      linha[strcspn(linha, "\r\n")] = '\0';

      char *sep = strrchr(linha, ';');
      if (!sep) continue;                       // linha vazia ou inválida
      *sep = '\0';

      char *fim;
      long p = strtol(sep + 1, &fim, 10);
      if (fim == sep + 1) continue;             // cabeçalho ("pontuacao") ou número inválido

      if (quant == capacidade) {
        capacidade *= 2;
        recorde *nova = realloc(lista, sizeof(recorde) * capacidade);
        if (!nova) { fclose(f); free(lista); return -1; }
        lista = nova;
      }
      snprintf(lista[quant].nome, sizeof(lista[quant].nome), "%s", linha);
      lista[quant].pontuacao = (int)p;
      lista[quant].ordem = quant;
      quant++;
    }
    fclose(f);
  }

  // 2) adiciona a nova pontuação
  if (quant == capacidade) {
    recorde *nova = realloc(lista, sizeof(recorde) * (capacidade + 1));
    if (!nova) { free(lista); return -1; }
    lista = nova;
  }
  snprintf(lista[quant].nome, sizeof(lista[quant].nome), "%s", (nome && nome[0]) ? nome : "Sem nome");
  // ';' e quebras de linha quebrariam o arquivo: troca por espaço
  for (char *c = lista[quant].nome; *c; c++)
    if (*c == ';' || *c == '\n' || *c == '\r') *c = ' ';
  lista[quant].pontuacao = pontuacao;
  lista[quant].ordem = quant;
  quant++;

  // 3) ordena da maior para a menor pontuação
  qsort(lista, quant, sizeof(recorde), comparar_recordes);

  // 4) reescreve o arquivo inteiro
  f = fopen(caminho, "w");
  if (!f) {
    perror("Erro ao salvar os recordes");
    free(lista);
    return -1;
  }
  fprintf(f, "nome;pontuacao\n");
  for (int i = 0; i < quant; i++)
    fprintf(f, "%s;%d\n", lista[i].nome, lista[i].pontuacao);
  fclose(f);

  free(lista);
  return 0;
}


/*


printf("%s", "Imprimindo as frases guardadas no struct\n");
for (int i = 0; i < faceis->tamanho; i++) {

  printf("%s\n", faceis->frases[i].frase);
  printf("%s\n", faceis->frases[i].traducao);
  printf("%s\n", faceis->frases[i].dica1);
  printf("%s\n", faceis->frases[i].dica2);
  printf("%s\n", faceis->frases[i].dica3);
  printf("\n");

}
*/
