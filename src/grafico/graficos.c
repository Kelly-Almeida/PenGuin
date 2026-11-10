//
// Created by sants on 2026-10-21.
//

#include "graficos.h"
#include "../infraestrutura/infra.h"
#include <stdio.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>


TRACO* criarTraco(COR_RGB cor, short espessura, VEC ponto ) {

    TRACO* tracoNovo = malloc(sizeof(TRACO));
    if (!tracoNovo) return NULL;

    tracoNovo->inicio.cor.r = cor.r;
    tracoNovo->inicio.cor.g = cor.g;
    tracoNovo->inicio.cor.b = cor.b;
    tracoNovo->inicio.espessura = espessura;
    tracoNovo->tamanho = 1; // índice do próximo espaço disponível (o intem inicial é o 0)
    tracoNovo->capacidade = 16; //capacidade inicial para 16 coordenadas
    tracoNovo->pontos = malloc(tracoNovo->capacidade * sizeof(VEC)); //alocando espaço para o array dinâmico que será redimensionado

    if (!tracoNovo->pontos) {
        free(tracoNovo);
        return NULL;
    }

    tracoNovo->pontos[0] = ponto;

    printf("Novo Traço, Ponto Inicial: {%d, %d}, espessura: %d, cor: {r:%d g:%d b:%d} \n", ponto.x, ponto.y, espessura, cor.r, cor.g, cor.b);

    return tracoNovo;
}

void addPontos(TRACO* traco, VEC coordenada) {
  if (traco->tamanho >= traco->capacidade) {
      traco->capacidade *= 2; //dobra a capacidade do traço
      VEC* temp = realloc(traco->pontos, traco->capacidade * sizeof(VEC));
      if (temp == NULL) {
          printf("Erro ao realocar memória!!");
          exit(EXIT_FAILURE);
      }
      traco->pontos = temp;
  }

  // check para evitar pontos duplicados no array, já que, com a resolução reduzida, dois pontos próximos acabam sendo mapeados para o mesmo pixel.
  if(traco->pontos[traco->tamanho - 1].x != coordenada.x || traco->pontos[traco->tamanho - 1].y != coordenada.y){
    traco->pontos[traco->tamanho].x = coordenada.x;
    traco->pontos[traco->tamanho].y = coordenada.y;
    traco->tamanho++;
  }

}

void desenharCirc(VEC ponto_inicial, VEC ponto, COR_RGB cor_rgb, float espessura) {
  ALLEGRO_COLOR cor = al_map_rgb(cor_rgb.r,cor_rgb.g,cor_rgb.b);
  al_draw_line(ponto_inicial.x, ponto_inicial.y, ponto.x, ponto.y, cor, espessura * 2);
  al_draw_filled_circle(ponto.x, ponto.y, espessura, cor);

}

void limparCanvas(ALLEGRO_BITMAP* canvas, COR_RGB cor,  ALLEGRO_DISPLAY* tela, FILA *filaDeTracos){
  al_set_target_bitmap(canvas);//Todo comando de desenho vai pra imagem
  al_clear_to_color(al_map_rgb(cor.r, cor.g, cor.b));
  al_set_target_backbuffer(tela);//Volta os comandos para a tela
  clearFila(filaDeTracos);
  printf("Limpar_tela\n");
  printf("Fila limpa!\n");
}


void menuInicial(TELA telinha, ALLEGRO_FONT *font) {
    ALLEGRO_COLOR VERDE = al_map_rgb(172, 225, 57);

    al_draw_filled_rectangle(0, 0, telinha.x, telinha.y, VERDE);

    al_draw_text(font, al_map_rgb(0,50,255), 900, 50, ALLEGRO_ALIGN_CENTRE, "abs");

    al_draw_filled_rounded_rectangle(telinha.x * 0.80, telinha.y*0.15,telinha.x * 0.98,telinha.y * 0.85,15,15, al_map_rgba(0,0,0,100));
}

void telaPrincipal(TELA telinha, ALLEGRO_FONT *font, deck *deck, int indice ) {
    ALLEGRO_COLOR VERDE = al_map_rgb(172, 225, 57);
    ALLEGRO_COLOR VERMELHO = al_map_rgb(255, 0, 0);
    ALLEGRO_COLOR AZUL = al_map_rgb(0, 0, 255);
    ALLEGRO_COLOR AMARELO = al_map_rgb(255, 255, 0);
    ALLEGRO_COLOR BRANCO = al_map_rgb(255, 255, 255);
    ALLEGRO_COLOR PRETO = al_map_rgb(0, 0, 0);
    ALLEGRO_COLOR LARANJA = al_map_rgb(255, 128, 0);
    ALLEGRO_COLOR ROXO = al_map_rgb(128, 0, 255);

    struct COR PRETO_PALE = {PRETO,{20, 20, 90, 75}};
    struct COR VERMELHO_PALE = {VERMELHO, {20, 105, 90, 160}};
    struct COR AMARELO_PALE = {AMARELO, {20, 190, 90, 245}};
    struct COR AZUL_PALE = {AZUL, {20, 280, 90, 335}};
    struct COR LARANJA_PALE = {LARANJA, {20, 370, 90, 425}};
    struct COR ROXO_PALE = {ROXO, {20, 450, 90, 500}};

    struct COR BRANCO_PALE = {BRANCO, {20, 530, 90, 580}};

    al_draw_filled_rectangle(0, 0, telinha.x, telinha.y, VERDE);

    /*cores*/
    al_draw_filled_rectangle(PRETO_PALE.coordenadas[0],PRETO_PALE.coordenadas[1], PRETO_PALE.coordenadas[2], PRETO_PALE.coordenadas[3], PRETO_PALE.cor);
    al_draw_filled_rectangle(VERMELHO_PALE.coordenadas[0],VERMELHO_PALE.coordenadas[1], VERMELHO_PALE.coordenadas[2], VERMELHO_PALE.coordenadas[3], VERMELHO_PALE.cor);
    al_draw_filled_rectangle(AMARELO_PALE.coordenadas[0],AMARELO_PALE.coordenadas[1], AMARELO_PALE.coordenadas[2], AMARELO_PALE.coordenadas[3], AMARELO_PALE.cor);
    al_draw_filled_rectangle(AZUL_PALE.coordenadas[0],AZUL_PALE.coordenadas[1], AZUL_PALE.coordenadas[2], AZUL_PALE.coordenadas[3], AZUL_PALE.cor);
    al_draw_filled_rectangle(BRANCO_PALE.coordenadas[0],BRANCO_PALE.coordenadas[1], BRANCO_PALE.coordenadas[2], BRANCO_PALE.coordenadas[3], BRANCO_PALE.cor);
    al_draw_filled_rectangle(LARANJA_PALE.coordenadas[0], LARANJA_PALE.coordenadas[1], LARANJA_PALE.coordenadas[2], LARANJA_PALE.coordenadas[3], LARANJA_PALE.cor);
    al_draw_filled_rectangle(ROXO_PALE.coordenadas[0], ROXO_PALE.coordenadas[1], ROXO_PALE.coordenadas[2], ROXO_PALE.coordenadas[3], ROXO_PALE.cor);

    al_draw_text(font, al_map_rgb(0,50,255), 900, 50, ALLEGRO_ALIGN_CENTRE, deck->frases[indice].ingles);

    al_draw_filled_rounded_rectangle(telinha.x * 0.80, telinha.y*0.15,telinha.x * 0.98,telinha.y * 0.85,15,15, al_map_rgba(0,0,0,100));
}

