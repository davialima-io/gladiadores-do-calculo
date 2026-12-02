#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_ttf.h>

#include "pause.h"
#include "jogo.h"
#include "jogador.h"
#include "tiro.h"
#include "inimigo.h"
#include "menu.h"
#include "fundo.h"
#include "equacao.h"
#include "tempo.h"
#include "alternativa.h"
#include "tela.h"

#define FPS 60
#define ALTERNATIVAS_Y 60
#define ALTERNATIVAS_ALTURA 140
#define FRAMES_ENTRE_PERGUNTAS 120
#define FRAMES_AVISO_NIVEL 120
#define AVISO_NIVEL_Y 300
#define PENALIDADE_ERRO 7.0
#define BONUS_TEMPO_INIMIGO 5.0
#define INTERVALO_DANO_INIMIGO 1.0

// Fonte das equacoes. Fica na pasta do jogo pra nao depender do Windows da maquina.
#define FONTE_EQUACAO_ARQUIVO "fonte.ttf"
#define FONTE_EQUACAO_TAMANHO 20

// Icone da janela e da barra de tarefas
#define ICONE_ARQUIVO "icone.png"

// Pontuacao
#define PONTOS_ACERTO 100
#define PONTOS_INIMIGO 50
#define SCORE_Y 10

// Posicao do score e do recorde no pause (entre o titulo e o primeiro botao)
#define PAUSE_SCORE_Y 175
#define PAUSE_RECORDE_Y 192

#define COR_PLACAR al_map_rgb(240, 200, 100)

typedef struct {
    Jogador jogador;
    Tiro tiros[MAX_TIROS];
    Inimigo inimigo;
    Equacao equacao;
    Pergunta pergunta;
    Tempo tempo;
    GameOverMotivo motivo_gameover;
    int vidas;
    double ultimo_dano_inimigo;
    int acertos;
    int nivel;
    int aviso_nivel;
    int espera_proxima;
    int score;
    int recorde;   // nao zera entre partidas, so quando o programa fecha e abre de novo
} Partida;

typedef struct {
    ALLEGRO_DISPLAY* tela;
    ALLEGRO_TIMER* timer;
    ALLEGRO_EVENT_QUEUE* fila;
    ALLEGRO_FONT* fonte;
    ALLEGRO_FONT* fonte_equacao;
    ALLEGRO_BITMAP* escudo;
    bool fundo_ok;
} Recursos;

// quanto mais alto o nivel, menos tempo ganha por acerto (minimo 5s)
static double bonus_tempo_por_nivel(int nivel) {
    double bonus = 8.0 - nivel;
    if (bonus < 5.0) bonus = 5.0;
    return bonus;
}

static void finalizar_recursos(Recursos* r) {
    if (r->escudo) al_destroy_bitmap(r->escudo);
    if (r->fonte) al_destroy_font(r->fonte);
    if (r->fonte_equacao) al_destroy_font(r->fonte_equacao);
    if (r->fila) al_destroy_event_queue(r->fila);
    if (r->timer) al_destroy_timer(r->timer);
    if (r->fundo_ok) fundo_finalizar();
    if (r->tela) al_destroy_display(r->tela);
}

// o icone e opcional, sem o arquivo o jogo abre com o icone padrao
// o Allegro copia a imagem, entao da pra liberar o bitmap logo depois
static void definir_icone(ALLEGRO_DISPLAY* tela) {
    ALLEGRO_BITMAP* icone = al_load_bitmap(ICONE_ARQUIVO);
    if (!icone) {
        printf("Aviso: %s nao encontrado, usando o icone padrao\n", ICONE_ARQUIVO);
        return;
    }

    al_set_display_icon(tela, icone);
    al_destroy_bitmap(icone);
}

static bool iniciar_recursos(Recursos* r) {
    memset(r, 0, sizeof(*r));

    if (!al_init() || !al_init_primitives_addon() || !al_init_image_addon()) return false;
    if (!al_install_keyboard() || !al_install_mouse()) return false;
    if (!al_init_font_addon() || !al_init_ttf_addon()) return false;

    srand((unsigned)time(NULL));

    r->tela = al_create_display(LARGURA_TELA, ALTURA_TELA);
    if (!r->tela) return false;

    definir_icone(r->tela);

    r->fundo_ok = fundo_inicializar();
    r->timer = al_create_timer(1.0 / FPS);
    r->fila = al_create_event_queue();
    r->fonte = al_create_builtin_font();
    r->fonte_equacao = al_load_ttf_font(FONTE_EQUACAO_ARQUIVO, FONTE_EQUACAO_TAMANHO, 0);
    r->escudo = al_load_bitmap("escudo_alternativa.png");

    if (!r->escudo) printf("Aviso: escudo_alternativa.png nao encontrado!\n");
    if (!r->fonte_equacao) printf("Erro: nao achei a fonte %s\n", FONTE_EQUACAO_ARQUIVO);

    if (!r->fundo_ok || !r->timer || !r->fila || !r->fonte || !r->fonte_equacao) {
        finalizar_recursos(r);
        return false;
    }

    al_register_event_source(r->fila, al_get_display_event_source(r->tela));
    al_register_event_source(r->fila, al_get_timer_event_source(r->timer));
    al_register_event_source(r->fila, al_get_keyboard_event_source());
    al_register_event_source(r->fila, al_get_mouse_event_source());

    return true;
}

// o recorde sobe junto com o score, assim o pause ja mostra o valor certo
static void adicionar_pontos(Partida* p, int pontos) {
    p->score += pontos;
    if (p->score > p->recorde) p->recorde = p->score;
}

static void nova_pergunta(Partida* p) {
    equacao_gerar_nova(&p->equacao, p->nivel);
    pergunta_de_equacao(&p->pergunta, &p->equacao, LARGURA_TELA, ALTERNATIVAS_Y, ALTERNATIVAS_ALTURA, p->nivel);
}

static void iniciar_partida(Partida* p) {
    jogador_inicializar(&p->jogador);
    tiros_inicializar(p->tiros);
    inimigo_inicializar(&p->inimigo);
    tempo_inicializar(&p->tempo);

    p->vidas = VIDAS_INICIAIS;
    // comeca "descarregado" pra o primeiro toque no inimigo ja tirar vida
    p->ultimo_dano_inimigo = al_get_time() - INTERVALO_DANO_INIMIGO;
    p->acertos = 0;
    p->nivel = 1;
    p->aviso_nivel = 0;
    p->espera_proxima = 0;
    p->score = 0;
    p->motivo_gameover = GAMEOVER_TEMPO;

    nova_pergunta(p);
}

// o inimigo so tira vida a cada INTERVALO_DANO_INIMIGO, senao zerava tudo em 1 segundo encostado
static void tratar_dano_do_inimigo(Partida* p) {
    double agora = al_get_time();

    if (agora - p->ultimo_dano_inimigo < INTERVALO_DANO_INIMIGO) return;
    if (!jogador_colidiu_com_inimigo(&p->jogador, &p->inimigo)) return;

    p->vidas--;
    p->ultimo_dano_inimigo = agora;
}

static void recompensar_morte_do_inimigo(Partida* p) {
    tempo_adicionar(&p->tempo, BONUS_TEMPO_INIMIGO);
    adicionar_pontos(p, PONTOS_INIMIGO);
    if (p->vidas < VIDAS_INICIAIS) p->vidas++;
}

static void tratar_tiros_no_inimigo(Partida* p) {
    for (int i = 0; i < MAX_TIROS; i++) {
        if (!p->tiros[i].ativo) continue;

        if (inimigo_colidiu_com_tiro(&p->inimigo, p->tiros[i].x, p->tiros[i].y)) {
            p->tiros[i].ativo = false;
            if (inimigo_receber_dano(&p->inimigo)) recompensar_morte_do_inimigo(p);
        }
    }
}

static void registrar_acerto(Partida* p) {
    tempo_adicionar(&p->tempo, bonus_tempo_por_nivel(p->nivel));
    adicionar_pontos(p, PONTOS_ACERTO);
    p->acertos++;

    int novo_nivel = equacao_nivel_para_acertos(p->acertos);
    if (novo_nivel > p->nivel) {
        p->nivel = novo_nivel;
        p->aviso_nivel = FRAMES_AVISO_NIVEL;
    }
}

static void tratar_tiros_nas_alternativas(Partida* p) {
    for (int i = 0; i < MAX_TIROS; i++) {
        if (!p->tiros[i].ativo) continue;

        int resultado = pergunta_testar_tiro(&p->pergunta, p->tiros[i].x, p->tiros[i].y);
        if (resultado == -1) continue;

        p->tiros[i].ativo = false;
        p->espera_proxima = FRAMES_ENTRE_PERGUNTAS;

        if (resultado == 1) {
            registrar_acerto(p);
        }
        else {
            tempo_adicionar(&p->tempo, -PENALIDADE_ERRO);
            p->vidas--;
        }
    }
}

// depois de responder espera um pouco antes de trocar a pergunta
static void avancar_pergunta(Partida* p) {
    if (!p->pergunta.respondida || p->espera_proxima <= 0) return;

    p->espera_proxima--;
    if (p->espera_proxima == 0) nova_pergunta(p);
}

// retorna false quando a partida acabou (tempo ou vidas)
// o mouse entra aqui pro jogador olhar pro lado certo
static bool atualizar_partida(Partida* p, float mouse_x, float mouse_y) {
    ALLEGRO_KEYBOARD_STATE teclado;

    tempo_atualizar(&p->tempo);
    if (p->tempo.decorrido >= p->tempo.duracao) {
        p->motivo_gameover = GAMEOVER_TEMPO;
        return false;
    }

    al_get_keyboard_state(&teclado);
    jogador_atualizar(&p->jogador, &teclado, mouse_x, mouse_y);
    tiros_atualizar(p->tiros);
    inimigo_atualizar(&p->inimigo, jogador_centro_x(&p->jogador), jogador_centro_y(&p->jogador));

    tratar_dano_do_inimigo(p);
    tratar_tiros_no_inimigo(p);
    tratar_tiros_nas_alternativas(p);

    if (p->vidas <= 0) {
        p->motivo_gameover = GAMEOVER_VIDAS;
        return false;
    }

    avancar_pergunta(p);
    if (p->aviso_nivel > 0) p->aviso_nivel--;

    return true;
}

static void desenhar_aviso_nivel(const Partida* p, ALLEGRO_FONT* fonte) {
    // a sombra preta atras deixa o texto legivel em qualquer fundo
    al_draw_textf(fonte, al_map_rgb(0, 0, 0), LARGURA_TELA / 2 + 2, AVISO_NIVEL_Y + 2, ALLEGRO_ALIGN_CENTER, "NIVEL %d!", p->nivel);
    al_draw_textf(fonte, al_map_rgb(255, 215, 0), LARGURA_TELA / 2, AVISO_NIVEL_Y, ALLEGRO_ALIGN_CENTER, "NIVEL %d!", p->nivel);
}

static void desenhar_score(const Partida* p, ALLEGRO_FONT* fonte) {
    al_draw_textf(fonte, al_map_rgb(255, 255, 0), LARGURA_TELA / 2, SCORE_Y, ALLEGRO_ALIGN_CENTER, "Score: %d", p->score);
}

// o pause.c nao conhece o score, entao o placar e desenhado aqui por cima do painel dele
static void desenhar_placar_pause(const Partida* p, ALLEGRO_FONT* fonte, const MenuPause* pause) {
    if (!pause->ativo) return;

    al_draw_textf(fonte, COR_PLACAR, LARGURA_TELA / 2, PAUSE_SCORE_Y, ALLEGRO_ALIGN_CENTER, "SCORE: %d", p->score);
    al_draw_textf(fonte, COR_PLACAR, LARGURA_TELA / 2, PAUSE_RECORDE_Y, ALLEGRO_ALIGN_CENTER, "RECORDE: %d", p->recorde);
}

static void desenhar_partida(Partida* p, Recursos* r, float mouse_x, float mouse_y, MenuPause* pause) {
    tela_preparar_frame(r->tela);

    // o fundo congela enquanto pausado
    if (!pause->ativo) fundo_atualizar();
    fundo_desenhar();

    equacao_desenhar(&p->equacao, r->fonte_equacao, LARGURA_TELA, ALTURA_TELA);
    pergunta_desenhar(&p->pergunta, r->fonte_equacao, r->escudo);

    jogador_desenhar(&p->jogador);
    jogador_desenhar_arma(&p->jogador, mouse_x, mouse_y);

    tiros_desenhar(p->tiros);
    inimigo_desenhar(&p->inimigo);

    // depois da cena e antes do HUD, pra borda nao cobrir texto nem coracoes
    alerta_vida_desenhar(p->vidas);

    tempo_desenhar(&p->tempo, r->fonte);
    al_draw_textf(r->fonte, al_map_rgb(255, 255, 0), LARGURA_TELA - 10, 24, ALLEGRO_ALIGN_RIGHT, "Nivel: %d", p->nivel);
    desenhar_score(p, r->fonte);

    if (p->aviso_nivel > 0) desenhar_aviso_nivel(p, r->fonte_equacao);

    vidas_desenhar(p->vidas);
    pause_desenhar(pause, r->fonte, LARGURA_TELA, ALTURA_TELA);
    desenhar_placar_pause(p, r->fonte, pause);

    al_flip_display();
}

// ESC abre e fecha o pause. O tempo parado e descontado do inicio pra o relogio nao andar durante o pause
static void alternar_pause(Partida* p, MenuPause* pause, double* inicio_pause) {
    if (!pause->ativo) {
        pause->ativo = true;
        *inicio_pause = al_get_time();
    }
    else {
        pause->ativo = false;
        p->tempo.inicio += al_get_time() - *inicio_pause;
    }
}

// o menu de pause usa coordenadas do jogo, entao o mouse precisa ser convertido
static PauseAcao tratar_evento_pause(Recursos* r, MenuPause* pause, const ALLEGRO_EVENT* evento) {
    ALLEGRO_EVENT evento_pause = *evento;

    if (evento->type == ALLEGRO_EVENT_MOUSE_AXES || evento->type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
        float mx = evento->mouse.x;
        float my = evento->mouse.y;
        tela_mouse_para_jogo(r->tela, &mx, &my);
        evento_pause.mouse.x = (int)mx;
        evento_pause.mouse.y = (int)my;
    }

    return pause_processar_evento(pause, &evento_pause, LARGURA_TELA, ALTURA_TELA);
}

// retorna true se o jogador pediu pra recomecar
static bool executar_partida(Recursos* r, Partida* p, bool* continuar_programa) {
    float mouse_x = LARGURA_TELA / 2.0f;
    float mouse_y = ALTURA_TELA / 2.0f;

    MenuPause pause;
    pause_inicializar(&pause);

    double inicio_pause = 0;
    bool recomecar = false;
    bool partida_acabou = false;

    al_flush_event_queue(r->fila);
    al_start_timer(r->timer);

    while (true) {
        ALLEGRO_EVENT evento;
        al_wait_for_event(r->fila, &evento);

        if (evento.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            *continuar_programa = false;
            break;
        }

        bool evento_do_pause = false;

        if (evento.type == ALLEGRO_EVENT_KEY_DOWN && evento.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
            evento_do_pause = true;
            alternar_pause(p, &pause, &inicio_pause);
        }
        else if (pause.ativo && (evento.type == ALLEGRO_EVENT_KEY_DOWN || evento.type == ALLEGRO_EVENT_MOUSE_AXES || evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN)) {
            evento_do_pause = true;
            PauseAcao acao = tratar_evento_pause(r, &pause, &evento);

            if (acao == PAUSE_CONTINUAR) {
                p->tempo.inicio += al_get_time() - inicio_pause;
            }
            else if (acao == PAUSE_RECOMECAR) {
                recomecar = true;
                break;
            }
            else if (acao == PAUSE_MENU_PRINCIPAL) {
                break;
            }
        }

        if (evento.type == ALLEGRO_EVENT_KEY_DOWN && evento.keyboard.keycode == ALLEGRO_KEY_F11) {
            tela_alternar_tela_cheia(r->tela);
        }

        if (evento.type == ALLEGRO_EVENT_MOUSE_AXES || evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
            mouse_x = evento.mouse.x;
            mouse_y = evento.mouse.y;
            tela_mouse_para_jogo(r->tela, &mouse_x, &mouse_y);
        }

        // so atira fora do pause (o clique que escolhe opcao do pause nao pode virar tiro)
        if (!pause.ativo && !evento_do_pause && evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && evento.mouse.button == 1) {
            tiro_disparar(p->tiros, jogador_centro_x(&p->jogador), jogador_centro_y(&p->jogador), mouse_x, mouse_y);
            // comeca a animacao de tiro do sprite
            p->jogador.atirando = true;
            p->jogador.frame_atual = 0;
        }

        if (evento.type == ALLEGRO_EVENT_TIMER) {
            if (pause.ativo) {
                desenhar_partida(p, r, mouse_x, mouse_y, &pause);
                continue;
            }

            if (!atualizar_partida(p, mouse_x, mouse_y)) {
                partida_acabou = true;
                break;
            }
            desenhar_partida(p, r, mouse_x, mouse_y, &pause);
        }
    }

    al_stop_timer(r->timer);
    al_flush_event_queue(r->fila);

    if (partida_acabou && *continuar_programa) {
        GameOverOpcao opcao = menu_gameover_executar(r->tela, p->motivo_gameover, p->score, p->recorde);

        if (opcao == GAMEOVER_JOGAR_NOVAMENTE) {
            recomecar = true;
        }
        else if (opcao == GAMEOVER_SAIR) {
            *continuar_programa = false;
        }
    }

    return recomecar;
}

int main(void) {
    Recursos recursos;
    Partida partida;
    bool continuar_programa = true;

    if (!iniciar_recursos(&recursos)) return 1;

    // o recorde comeca em 0 toda vez que o jogo abre
    partida.recorde = 0;

    while (continuar_programa) {
        if (menu_executar(recursos.tela, partida.recorde) == MENU_SAIR) break;

        bool recomecar;

        do {
            iniciar_partida(&partida);
            recomecar = executar_partida(&recursos, &partida, &continuar_programa);

            // libera os sprites do jogador e do inimigo no fim de cada partida
            jogador_finalizar(&partida.jogador);
            inimigo_finalizar(&partida.inimigo);
        } while (recomecar && continuar_programa);
    }

    finalizar_recursos(&recursos);

    return 0;
}