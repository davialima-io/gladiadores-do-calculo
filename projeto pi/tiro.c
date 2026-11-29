// tiro: lanca arremessavel (voo, giro e impacto)
#include "tiro.h"
#include "jogo.h"
#include <allegro5/allegro_primitives.h>
#include <math.h>
#include <stdio.h>

#define VELOCIDADE_TIRO 10
#define RAIO_TIRO 5

// tempo de um tick do jogo (60 fps), usado pra contar as animacoes
#define PASSO_TIRO (1.0f / 60.0f)
#define PI_FLOAT 3.14159265f

// lanca.png (2172x724, fundo transparente): linha de cima = voo, linha de baixo = giro
#define LANCA_SHEET_LARGURA 2172
#define LANCA_SHEET_ALTURA 724
#define LANCA_FRAMES_VOO 7
#define LANCA_FRAMES_GIRO 10
#define LANCA_ESCALA 0.42f

// a lanca tem uns 285 px no png, a metade serve pra achar o meio dela a partir da ponta
#define LANCA_METADE_COMPRIMENTO (142 * LANCA_ESCALA)

// primeiro toca o voo, depois ela passa a girar (aumente LANCA_TEMPO_VOO pra girar menos)
#define LANCA_TEMPO_VOO 0.30f
#define TEMPO_FRAME_VOO 0.05f
#define TEMPO_FRAME_GIRO 0.04f

// o png nao tem frames de impacto, entao ele e desenhado com primitivas
#define TEMPO_IMPACTO 0.30f
#define IMPACTO_FAISCAS 8
#define IMPACTO_RAIO_CLARAO 14
#define IMPACTO_RAIO_ANEL 30

static ALLEGRO_BITMAP* lanca_sheet = NULL;

// posicao de cada frame no png
// meio = meio do cabo dentro do frame, angulo = direcao cauda -> ponta em radianos (y pra baixo)
typedef struct {
    int x, y, w, h;
    float meio_x, meio_y;
    float angulo;
} FrameLanca;

static const FrameLanca FRAMES_VOO[LANCA_FRAMES_VOO] = {
    { 44, 123, 284, 73, 141.5f, 29.5f, -0.1231f },
    { 366, 112, 282, 77, 140.5f, 32.5f, -0.1449f },
    { 683, 111, 284, 77, 141.5f, 32.0f, -0.1404f },
    { 986, 109, 253, 79, 126.0f, 36.0f, -0.1959f },
    { 1267, 109, 251, 75, 125.0f, 33.0f, -0.1820f },
    { 1554, 102, 252, 84, 125.5f, 41.5f, -0.2683f },
    { 1841, 95, 282, 116, 140.5f, 56.5f, -0.3576f },
};
static const FrameLanca FRAMES_GIRO[LANCA_FRAMES_GIRO] = {
    { 23, 462, 245, 80, 122.0f, 35.5f, -0.1505f },
    { 325, 373, 87, 230, 43.5f, 114.5f, -1.8714f },
    { 534, 361, 115, 240, 54.0f, 119.5f, -1.9882f },
    { 728, 395, 170, 191, 84.5f, 92.0f, -2.3137f },
    { 961, 371, 85, 239, 45.0f, 119.0f, -1.7698f },
    { 1170, 371, 72, 239, 38.0f, 119.0f, -1.6962f },
    { 1345, 371, 128, 239, 66.5f, 119.0f, -1.1071f },
    { 1545, 382, 122, 233, 64.0f, 116.0f, -1.1141f },
    { 1772, 384, 101, 226, 57.5f, 112.5f, -1.2174f },
    { 1983, 371, 121, 244, 63.0f, 121.5f, -1.1321f },
};
// confere o tamanho porque as tabelas de frames so valem pra esse png
static ALLEGRO_BITMAP* carregar_lanca(void) {
    ALLEGRO_BITMAP* bmp = al_load_bitmap("lanca.png");
    if (!bmp) {
        printf("AVISO: lanca.png nao encontrado, usando a bolinha\n");
        return NULL;
    }

    int largura = al_get_bitmap_width(bmp);
    int altura = al_get_bitmap_height(bmp);
    if (largura != LANCA_SHEET_LARGURA || altura != LANCA_SHEET_ALTURA) {
        printf("AVISO: lanca.png tem %dx%d e o esperado e %dx%d, usando a bolinha\n", largura, altura, LANCA_SHEET_LARGURA, LANCA_SHEET_ALTURA);
        al_destroy_bitmap(bmp);
        return NULL;
    }
    return bmp;
}

void tiros_inicializar(Tiro tiros[]) {
    for (int i = 0; i < MAX_TIROS; i++) {
        tiros[i].ativo = false;
    }

    tiros_finalizar();
    lanca_sheet = carregar_lanca();
}

void tiro_disparar(Tiro tiros[], float origem_x, float origem_y, float alvo_x, float alvo_y) {
    float dx = alvo_x - origem_x;
    float dy = alvo_y - origem_y;
    float distancia = sqrtf(dx * dx + dy * dy);

    // mouse bem em cima da mao, nao tem direcao pra atirar
    if (distancia == 0) return;

    float direcao_x = dx / distancia;
    float direcao_y = dy / distancia;

    for (int i = 0; i < MAX_TIROS; i++) {
        if (tiros[i].ativo) continue;

        // a mao segura o meio da lanca, entao a ponta nasce meia lanca na frente dela
        tiros[i].x = origem_x + direcao_x * LANCA_METADE_COMPRIMENTO;
        tiros[i].y = origem_y + direcao_y * LANCA_METADE_COMPRIMENTO;
        tiros[i].velocidade = VELOCIDADE_TIRO;
        tiros[i].direcao_x = direcao_x;
        tiros[i].direcao_y = direcao_y;
        tiros[i].estado = TIRO_VOANDO;
        tiros[i].tempo_estado = 0;
        tiros[i].ativo = true;
        return;
    }
}

bool tiro_voando(const Tiro* tiro) {
    return tiro->ativo && tiro->estado == TIRO_VOANDO;
}

void tiro_impactar(Tiro* tiro) {
    tiro->estado = TIRO_IMPACTO;
    tiro->tempo_estado = 0;
}

static void atualizar_tiro(Tiro* t) {
    t->tempo_estado += PASSO_TIRO;

    if (t->estado == TIRO_IMPACTO) {
        // acabou a animacao de impacto, libera a vaga no vetor
        if (t->tempo_estado >= TEMPO_IMPACTO) t->ativo = false;
        return;
    }

    t->x += t->direcao_x * t->velocidade;
    t->y += t->direcao_y * t->velocidade;

    // o chao da arena e cenario solido
    if (t->y >= CHAO_Y) {
        t->y = CHAO_Y;
        tiro_impactar(t);
        return;
    }

    // saiu da tela, libera a vaga no vetor
    if (t->x < 0 || t->x > LARGURA_TELA || t->y < 0 || t->y > ALTURA_TELA) t->ativo = false;
}

void tiros_atualizar(Tiro tiros[]) {
    for (int i = 0; i < MAX_TIROS; i++) {
        if (tiros[i].ativo) atualizar_tiro(&tiros[i]);
    }
}

// o blender padrao do Allegro espera a cor ja multiplicada pelo alpha
static ALLEGRO_COLOR cor_com_alpha(float r, float g, float b, float alpha) {
    return al_map_rgba_f(r * alpha, g * alpha, b * alpha, alpha);
}

static void desenhar_impacto(const Tiro* t) {
    float p = t->tempo_estado / TEMPO_IMPACTO;
    if (p > 1) p = 1;
    float alpha = 1 - p;

    // clarao no meio, anel que abre e faiscas saindo pra fora
    al_draw_filled_circle(t->x, t->y, IMPACTO_RAIO_CLARAO * alpha, cor_com_alpha(1.0f, 0.95f, 0.6f, alpha));
    al_draw_circle(t->x, t->y, 6 + IMPACTO_RAIO_ANEL * p, cor_com_alpha(1.0f, 0.65f, 0.15f, alpha), 1 + 3 * alpha);

    for (int i = 0; i < IMPACTO_FAISCAS; i++) {
        float angulo = i * 2 * PI_FLOAT / IMPACTO_FAISCAS + 0.3f;
        float inicio = 8 + 24 * p;
        float fim = inicio + 4 + 10 * alpha;
        al_draw_line(t->x + cosf(angulo) * inicio, t->y + sinf(angulo) * inicio, t->x + cosf(angulo) * fim, t->y + sinf(angulo) * fim, cor_com_alpha(1.0f, 0.9f, 0.3f, alpha), 2);
    }
}

// voo: o desenho gira pra ficar na direcao do tiro
// giro: os frames ja trazem a lanca em varios angulos, entao so espelha conforme o lado
static void desenhar_lanca(const Tiro* t) {
    bool pra_esquerda = t->direcao_x < 0;
    bool girando = t->tempo_estado >= LANCA_TEMPO_VOO;
    const FrameLanca* f;
    float rotacao = 0;

    if (girando) {
        f = &FRAMES_GIRO[(int)((t->tempo_estado - LANCA_TEMPO_VOO) / TEMPO_FRAME_GIRO) % LANCA_FRAMES_GIRO];
    }
    else {
        f = &FRAMES_VOO[(int)(t->tempo_estado / TEMPO_FRAME_VOO) % LANCA_FRAMES_VOO];
        float direcao = atan2f(t->direcao_y, t->direcao_x);
        // espelhado a lanca aponta pra esquerda, entao o angulo do frame tambem espelha
        rotacao = pra_esquerda ? direcao - PI_FLOAT + f->angulo : direcao - f->angulo;
    }

    // o meio do desenho fica meia lanca atras da ponta
    float centro_x = t->x - t->direcao_x * LANCA_METADE_COMPRIMENTO;
    float centro_y = t->y - t->direcao_y * LANCA_METADE_COMPRIMENTO;
    float pivo_x = pra_esquerda ? f->w - f->meio_x : f->meio_x;
    int espelho = pra_esquerda ? ALLEGRO_FLIP_HORIZONTAL : 0;

    al_draw_tinted_scaled_rotated_bitmap_region(lanca_sheet, f->x, f->y, f->w, f->h, al_map_rgb(255, 255, 255), pivo_x, f->meio_y, centro_x, centro_y, LANCA_ESCALA, LANCA_ESCALA, rotacao, espelho);
}

void tiros_desenhar(Tiro tiros[]) {
    for (int i = 0; i < MAX_TIROS; i++) {
        if (!tiros[i].ativo) continue;

        if (tiros[i].estado == TIRO_IMPACTO) {
            desenhar_impacto(&tiros[i]);
        }
        else if (lanca_sheet) {
            desenhar_lanca(&tiros[i]);
        }
        else {
            al_draw_filled_circle(tiros[i].x, tiros[i].y, RAIO_TIRO, al_map_rgb(255, 220, 0));
        }
    }
}

void tiros_finalizar(void) {
    if (lanca_sheet) {
        al_destroy_bitmap(lanca_sheet);
        lanca_sheet = NULL;
    }
}