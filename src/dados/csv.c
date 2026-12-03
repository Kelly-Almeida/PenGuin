#include "csv.h"
#include "stdio.h"
#include "stdlib.h"
#include <string.h>
#include <stdbool.h>
#include <allegro5/allegro.h>   // al_get_standard_path, al_make_directory (pasta dos recordes)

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

const char *caminho_recordes(void) {
  static char caminho[1024] = "";
  if (caminho[0]) return caminho;            // já calculado antes

  snprintf(caminho, sizeof(caminho), "recordes.csv");   // padrão: pasta atual
#ifdef _WIN32
  // Pasta de dados do usuário. O nome vem de al_set_org_name/al_set_app_name (no main).
  ALLEGRO_PATH *pasta = al_get_standard_path(ALLEGRO_USER_DATA_PATH);
  if (pasta) {
    // a pasta não existe na primeira execução: cria (e as pastas acima dela)
    if (al_make_directory(al_path_cstr(pasta, ALLEGRO_NATIVE_PATH_SEP))) {
      al_set_path_filename(pasta, "recordes.csv");
      snprintf(caminho, sizeof(caminho), "%s", al_path_cstr(pasta, ALLEGRO_NATIVE_PATH_SEP));
    }
    al_destroy_path(pasta);
  }
#endif
  printf("Arquivo de recordes: %s\n", caminho);
  return caminho;
}

// Junta a[0..na) e b[0..nb), ambos em ordem decrescente de pontuação, em r[0..na+nb).
// Pré-condições: r com pelo menos na + nb posições; a e b ordenados.
static void intercalar(const recorde a[], int na, const recorde b[], int nb, recorde r[]) {
  int i = 0, j = 0, k = 0;                 // i: cabeça de a, j: cabeça de b, k: próxima posição de r
  while (i < na && j < nb) {
    if (a[i].pontuacao >= b[j].pontuacao) r[k++] = a[i++];   // >= : no empate, sai o de a (mantém a ordem antiga)
    else                                  r[k++] = b[j++];
  }
  while (i < na) r[k++] = a[i++];          // sobrou de a
  while (j < nb) r[k++] = b[j++];          // sobrou de b
}


/* Lê uma linha "nome;pontuacao" para r. Retorna false para cabeçalho ou linha inválida. */
static bool ler_linha_recorde(char *linha, recorde *r) {
  linha[strcspn(linha, "\r\n")] = '\0';

  char *sep = strrchr(linha, ';');
  if (!sep) return false;                   // linha vazia ou inválida
  *sep = '\0';

  char *fim;
  long p = strtol(sep + 1, &fim, 10);
  if (fim == sep + 1) return false;         // cabeçalho ("pontuacao") ou número inválido

  snprintf(r->nome, sizeof(r->nome), "%s", linha);
  r->pontuacao = (int)p;
  return true;
}

int ler_recordes(const char *caminho, recorde *lista, int max) {
  FILE *f = fopen(caminho, "r");
  if (!f) return 0;

  char linha[256];
  int quant = 0;
  while (quant < max && fgets(linha, sizeof(linha), f)) {
    if (ler_linha_recorde(linha, &lista[quant])) quant++;
  }
  fclose(f);
  return quant;
}

int salvar_pontuacao(const char *caminho, const char *nome, int pontuacao) {
  int capacidade = 16, quant = 0;
  recorde *antigos = malloc(sizeof(recorde) * capacidade);
  if (!antigos) return -1;

  // 1) lê os recordes que já existem. O arquivo é sempre gravado ordenado, então
  //    `antigos` já está em ordem decrescente (ou vazio, se o arquivo não existe).
  FILE *f = fopen(caminho, "r");
  if (f) {
    char linha[256];
    recorde r;
    while (fgets(linha, sizeof(linha), f)) {
      if (!ler_linha_recorde(linha, &r)) continue;

      if (quant == capacidade) {
        capacidade *= 2;
        recorde *nova = realloc(antigos, sizeof(recorde) * capacidade);
        if (!nova) { fclose(f); free(antigos); return -1; }
        antigos = nova;
      }
      antigos[quant++] = r;
    }
    fclose(f);
  }

  // 2) a pontuação nova: uma lista de 1 elemento, que já está ordenada
  recorde novo;
  snprintf(novo.nome, sizeof(novo.nome), "%s", (nome && nome[0]) ? nome : "Sem nome");
  // ';' e quebras de linha quebrariam o arquivo: troca por espaço
  for (char *c = novo.nome; *c; c++)
    if (*c == ';' || *c == '\n' || *c == '\r') *c = ' ';
  novo.pontuacao = pontuacao;

  // 3) junta as duas listas ordenadas. No empate sai o de `antigos` primeiro,
  //    então a nova pontuação fica depois de todas as antigas maiores ou iguais a ela.
  recorde *todos = malloc(sizeof(recorde) * (quant + 1));
  if (!todos) { free(antigos); return -1; }
  intercalar(antigos, quant, &novo, 1, todos);

  int posicao = 0;   // quantos antigos ficaram na frente da nova pontuação
  while (posicao < quant && antigos[posicao].pontuacao >= pontuacao) posicao++;
  free(antigos);

  // 4) reescreve o arquivo inteiro
  f = fopen(caminho, "w");
  if (!f) {
    perror("Erro ao salvar os recordes");
    free(todos);
    return -1;
  }
  fprintf(f, "nome;pontuacao\n");
  for (int i = 0; i < quant + 1; i++)
    fprintf(f, "%s;%d\n", todos[i].nome, todos[i].pontuacao);
  fclose(f);

  free(todos);
  return posicao;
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
