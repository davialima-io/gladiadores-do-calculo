#ifndef TIRO_H
#define TIRO_H

#include <stdbool.h>

#define MAX_TIROS 50

// voando = anda e pode acertar coisas, impacto = so toca a animacao e some
typedef enum {
    TIRO_VOANDO,
    TIRO_IMPACTO
} EstadoTiro;

// Projetil disparado pelo jogador (a lanca arremessavel)
typedef struct {
    float x;   // ponta da lanca, e esse ponto que colide com as coisas
    float y;
    float velocidade;
    float direcao_x;   // direcao ja normalizada (tamanho 1)
    float direcao_y;
    bool ativo;
    EstadoTiro estado;
    float tempo_estado;   // segundos desde que entrou no estado atual
} Tiro;

// Carrega o sprite da lanca e libera todas as vagas. Chamar no comeco de cada partida.
void tiros_inicializar(Tiro tiros[]);

// Cria uma lanca com o meio dela em origem_x, origem_y (a mao do jogador), indo em direcao ao alvo.
// Se nao tiver vaga no vetor, ignora o clique.
void tiro_disparar(Tiro tiros[], float origem_x, float origem_y, float alvo_x, float alvo_y);

// So lanca voando acerta coisas, quem esta no impacto ja acertou
bool tiro_voando(const Tiro* tiro);

// Comeca a animacao de impacto. Quando ela acaba o tiro sai do vetor sozinho.
void tiro_impactar(Tiro* tiro);

void tiros_atualizar(Tiro tiros[]);
void tiros_desenhar(Tiro tiros[]);

// Libera o sprite da lanca. Chamar no fim de cada partida.
void tiros_finalizar(void);

#endif