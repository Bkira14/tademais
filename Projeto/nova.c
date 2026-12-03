/*
    FASE 2 - Neutralizacao com KOH
    Modulo chamado pelo projeto principal.
    Nao possui main() proprio; reutiliza os recursos Allegro do jogo principal.
    Arquivos esperados na mesma pasta:
      fundo.png, ani.png, menu.png (opcional),
      caldeirao_vermelho.png, caldeirao_azul.png,
      pocao_H2SO4.png, pocao_KOH.png, pocao_K2SO4.png,
      pocao_HCl.png, pocao_NaOH.png, pocao_NaCl.png,
      pocao_CO2.png
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include <locale.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_font.h>

#define LARGURA_TELA 1920
#define ALTURA_TELA 1000
#define TOTAL_POCOES 6
#define VIDA_INICIAL 3

typedef struct {
    float x, y, xInicial, yInicial, largura, altura;
    ALLEGRO_BITMAP* imagem;
    const char* formula;
    bool visivel;
} Pocao;

typedef struct {
    float x1, y1, x2, y2;
    const char* texto;
} Botao;

typedef enum { MENU, JOGO, INSTRUCAO } Tela;
typedef enum { ESCOLHER_BASE = 1, NEUTRALIZAR = 2, IDENTIFICAR_SAL = 3 } Parte;

static ALLEGRO_BITMAP* carregarBitmap(const char* arquivo) {
    ALLEGRO_BITMAP* bmp = al_load_bitmap(arquivo);
    if (!bmp) fprintf(stderr, "Aviso: nao foi possivel carregar %s\n", arquivo);
    return bmp;
}

static void liberarBitmap(ALLEGRO_BITMAP** bmp) {
    if (bmp && *bmp) {
        al_destroy_bitmap(*bmp);
        *bmp = NULL;
    }
}

static bool dentro(float x, float y, Botao b) {
    return x >= b.x1 && x <= b.x2 && y >= b.y1 && y <= b.y2;
}

static void desenharBotao(ALLEGRO_FONT* fonte, Botao b) {
    al_draw_filled_rectangle(b.x1, b.y1, b.x2, b.y2, al_map_rgb(65, 35, 80));
    al_draw_rectangle(b.x1, b.y1, b.x2, b.y2, al_map_rgb(180, 140, 200), 3);
    al_draw_text(fonte, al_map_rgb(255, 255, 255),
        (b.x1 + b.x2) / 2, (b.y1 + b.y2) / 2 - 5, ALLEGRO_ALIGN_CENTER, b.texto);
}

static void desenharFundo(ALLEGRO_BITMAP* bmp) {
    if (bmp) al_draw_scaled_bitmap(bmp, 0, 0,
        al_get_bitmap_width(bmp), al_get_bitmap_height(bmp),
        0, 0, LARGURA_TELA, ALTURA_TELA, 0);
    else al_clear_to_color(al_map_rgb(20, 15, 25));
}

static void carregarPocao(Pocao* p, const char* arquivo) {
    if (!p->imagem) p->imagem = carregarBitmap(arquivo);
}

static void liberarPocoes(Pocao pocoes[]) {
    for (int i = 0; i < TOTAL_POCOES; i++) liberarBitmap(&pocoes[i].imagem);
}

static void reiniciarPocoes(Pocao pocoes[]) {
    for (int i = 0; i < TOTAL_POCOES; i++) {
        pocoes[i].x = pocoes[i].xInicial;
        pocoes[i].y = pocoes[i].yInicial;
        pocoes[i].visivel = true;
    }
}

static void carregarRecursosJogo(ALLEGRO_BITMAP** fundo, ALLEGRO_BITMAP** ani,
    ALLEGRO_BITMAP** caldeiraoVermelho, Pocao pocoes[]) {
    if (!*fundo) *fundo = carregarBitmap("fundo.png");
    if (!*ani) *ani = carregarBitmap("ani.png");
    if (!*caldeiraoVermelho) *caldeiraoVermelho = carregarBitmap("caldeirao_vermelho.png");

    carregarPocao(&pocoes[0], "pocao_H2SO4.png");
    carregarPocao(&pocoes[1], "pocao_KOH.png");
    carregarPocao(&pocoes[2], "pocao_K2SO4.png");
    carregarPocao(&pocoes[3], "pocao_NaOH.png");
    carregarPocao(&pocoes[4], "pocao_NaCl.png");
    carregarPocao(&pocoes[5], "pocao_CO2.png");
}

static void desenharMedidor(ALLEGRO_FONT* fonte, float atual, float alvo) {
    const float x = 1275, y = 530, largura = 44, altura = 270, maximo = 6.0f;
    al_draw_filled_rectangle(x - 25, y - 55, x + 119, y + altura + 45, al_map_rgba(25, 15, 38, 225));
    al_draw_rectangle(x - 25, y - 55, x + 119, y + altura + 45, al_map_rgb(180, 140, 200), 3);
    al_draw_text(fonte, al_map_rgb(230, 200, 255), x + 47, y - 42,
        ALLEGRO_ALIGN_CENTER, "MEDIDOR MAGICO");
    al_draw_textf(fonte, al_map_rgb(255, 130, 130), x + 47, y - 24,
        ALLEGRO_ALIGN_CENTER, "Acido: 2 un. H2SO4");
    al_draw_filled_rectangle(x, y, x + largura, y + altura, al_map_rgb(35, 25, 45));

    float proporcao = atual / maximo;
    if (proporcao < 0) proporcao = 0;
    if (proporcao > 1) proporcao = 1;
    float h = altura * proporcao;
    float diferenca = fabsf(atual - alvo);
    ALLEGRO_COLOR cor = atual < alvo - 0.25f ? al_map_rgb(240, 180, 50) :
        diferenca <= 0.25f ? al_map_rgb(70, 220, 130) : al_map_rgb(235, 75, 75);
    if (h > 0) al_draw_filled_rectangle(x + 2, y + altura - h, x + largura - 2, y + altura - 2, cor);
    al_draw_rectangle(x, y, x + largura, y + altura, al_map_rgb(210, 185, 230), 3);

    for (int u = 1; u <= 6; u++) {
        float ym = y + altura - (altura * (float)u / maximo);
        al_draw_line(x - 6, ym, x + largura + 6, ym, al_map_rgb(200, 200, 200), 1);
        al_draw_textf(fonte, al_map_rgb(220, 220, 220), x + largura + 12, ym - 4, 0, "%d un", u);
    }
    float ya = y + altura - (altura * alvo / maximo);
    al_draw_line(x - 10, ya, x + largura + 10, ya, al_map_rgb(100, 255, 160), 3);
    al_draw_textf(fonte, al_map_rgb(255, 255, 255), x + 47, y + altura + 16,
        ALLEGRO_ALIGN_CENTER, "KOH: %.1f / %.0f", atual, alvo);
}

static void desenharGrimorio(ALLEGRO_FONT* fonte) {
    ALLEGRO_COLOR texto = al_map_rgb(65, 35, 20), linha = al_map_rgb(145, 112, 75);
    al_draw_filled_rectangle(0, 0, LARGURA_TELA, ALTURA_TELA, al_map_rgba(0, 0, 0, 180));
    al_draw_filled_rectangle(460, 150, 1460, 850, al_map_rgb(218, 190, 135));
    al_draw_rectangle(460, 150, 1460, 850, al_map_rgb(75, 40, 20), 8);
    al_draw_line(960, 165, 960, 835, al_map_rgb(110, 75, 40), 4);
    al_draw_filled_rectangle(1390, 160, 1430, 200, al_map_rgb(130, 35, 35));
    al_draw_text(fonte, al_map_rgb(255, 255, 255), 1410, 168, ALLEGRO_ALIGN_CENTER, "X");

    al_draw_text(fonte, texto, 710, 205, ALLEGRO_ALIGN_CENTER, "GRIMORIO DE QUIMICA");
    al_draw_text(fonte, texto, 1210, 205, ALLEGRO_ALIGN_CENTER, "ANOTACOES DA BRUXA");
    al_draw_text(fonte, texto, 485, 250, 0, "FASE 2 - COMPOSTOS");
    al_draw_text(fonte, texto, 485, 290, 0, "H2SO4  - acido sulfurico");
    al_draw_text(fonte, texto, 485, 325, 0, "KOH    - hidroxido de potassio");
    al_draw_text(fonte, texto, 485, 360, 0, "K2SO4  - sulfato de potassio");
    al_draw_line(480, 400, 940, 400, linha, 2);
    al_draw_text(fonte, texto, 485, 430, 0, "Equacao balanceada:");
    al_draw_text(fonte, texto, 485, 470, 0, "H2SO4 + 2 KOH -> K2SO4 + 2 H2O");
    al_draw_text(fonte, texto, 485, 525, 0, "O acido fornece o ion sulfato (SO4 2-).");
    al_draw_text(fonte, texto, 485, 560, 0, "A base fornece ions potassio (K+).");
    al_draw_text(fonte, texto, 485, 595, 0, "K+ + SO4 2- formam K2SO4.");
    al_draw_text(fonte, texto, 485, 650, 0, "A neutralizacao completa exige proporcao 1:2.");
    al_draw_text(fonte, texto, 990, 250, 0, "PASSO A PASSO DA NEUTRALIZACAO");
    al_draw_text(fonte, texto, 990, 300, 0, "1. Identifique a base: KOH.");
    al_draw_text(fonte, texto, 990, 345, 0, "2. Use 2 mols de KOH para cada");
    al_draw_text(fonte, texto, 1015, 370, 0, "mol de H2SO4.");
    al_draw_text(fonte, texto, 990, 425, 0, "3. H+ reage com OH- e forma agua.");
    al_draw_text(fonte, texto, 990, 480, 0, "4. K+ combina com SO4 2- e forma");
    al_draw_text(fonte, texto, 1015, 505, 0, "o sal K2SO4.");
    al_draw_line(985, 565, 1440, 565, linha, 2);
    al_draw_text(fonte, texto, 990, 600, 0, "LEMBRETE:");
    al_draw_text(fonte, texto, 990, 640, 0, "H2SO4 + 2KOH -> K2SO4 + 2H2O");
    al_draw_text(fonte, texto, 990, 690, 0, "2 unidades de acido exigem 4 de KOH.");
}

static void desenharCoracoes(int vidas) {
    for (int v = 0; v < vidas; v++) {
        float x = 30 + v * 60, y = 25;
        ALLEGRO_COLOR vermelho = al_map_rgb(255, 0, 0);
        al_draw_filled_circle(x + 15, y + 15, 13, vermelho);
        al_draw_filled_circle(x + 33, y + 15, 13, vermelho);
        al_draw_filled_triangle(x + 3, y + 19, x + 45, y + 19, x + 24, y + 47, vermelho);
    }
}

int executarFase2(ALLEGRO_DISPLAY* display, ALLEGRO_EVENT_QUEUE* fila,
    ALLEGRO_TIMER* timer, ALLEGRO_FONT* fonte, int* vidasCompartilhadas) {

    if (!display || !fila || !timer || !fonte || !vidasCompartilhadas) {
        fprintf(stderr, "Recursos invalidos ao iniciar a Fase 2.\n");
        return 0;
    }

    ALLEGRO_BITMAP* fundo = NULL, * ani = NULL, * caldeiraoVermelho = NULL, * caldeiraoAzul = NULL;
    Pocao pocoes[TOTAL_POCOES] = {
        { 220,20,220,20,120,150,NULL,"H2SO4",true },
        { 90,195,90,195,120,150,NULL,"KOH",true },
        { 290,345,290,345,120,150,NULL,"K2SO4",true },
        { 1530,25,1530,25,120,150,NULL,"NaOH",true },
        { 1680,195,1680,195,120,150,NULL,"NaCl",true },
        { 1530,370,1530,370,120,150,NULL,"CO2",true }
    };

    Botao jogar = { 760,400,1160,480,"JOGAR" };
    Botao instrucoes = { 760,510,1160,590,"INSTRUCOES" };
    Botao sair = { 760,620,1160,700,"SAIR" };
    Botao grimorio = { 1650,850,1850,950,"GRIMORIO" };
    Botao continuar = { 825,570,1095,650,"CONTINUAR" };
    Botao voltarMenu = { 650,570,920,650,"VOLTAR AO MENU" };
    Botao tentarNovamente = { 1000,570,1270,650,"TENTAR NOVAMENTE" };
    Botao concluir = { 800,570,1120,650,"CONCLUIR FASE 2" };

    Tela tela = JOGO;
    Parte parte = ESCOLHER_BASE;
    int vidas = *vidasCompartilhadas;
    if (vidas <= 0) vidas = VIDA_INICIAL;
    bool rodando = true, redesenhar = true, grimorioAberto = false;
    bool fase2Concluida = false;
    bool janelaFechada = false;
    bool popupAcerto = false, popupDerrota = false, popupConcluido = false;
    bool caldeiraoAtivo = false, arrastando = false, aniFalando = true;
    int selecionada = -1;
    float offsetX = 0, offsetY = 0;
    float baseDespejada = 0.0f;
    const float acido = 2.0f, alvo = 4.0f, capacidade = 6.0f, velocidade = 1.6f / 60.0f;
    const int indiceBase = 1, indiceSal = 2;
    const float calX1 = 450, calY1 = 450, calX2 = 1450, calY2 = 980;
    double inicioFala = 0;
    int etapaFala = 0;

    carregarRecursosJogo(&fundo, &ani, &caldeiraoVermelho, pocoes);
    caldeiraoAzul = carregarBitmap("caldeirao_azul.png");
    inicioFala = al_get_time();

    while (rodando) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(fila, &ev);

        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            janelaFechada = true;
            rodando = false;
        }

        if (ev.type == ALLEGRO_EVENT_TIMER) {
            redesenhar = true;
            if (tela == JOGO && parte == ESCOLHER_BASE && aniFalando) {
                double decorrido = al_get_time() - inicioFala;
                if (decorrido >= 15.0) aniFalando = false;
                else if (decorrido >= 5.0) etapaFala = 1;
            }
            if (tela == JOGO && parte == NEUTRALIZAR && !grimorioAberto &&
                !popupDerrota && arrastando && selecionada == indiceBase) {
                float cx = pocoes[selecionada].x + pocoes[selecionada].largura / 2;
                float cy = pocoes[selecionada].y + pocoes[selecionada].altura / 2;
                if (cx >= calX1 && cx <= calX2 && cy >= calY1 && cy <= calY2) {
                    baseDespejada += velocidade;
                    if (baseDespejada > capacidade) baseDespejada = capacidade;
                }
            }
        }

        if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && ev.mouse.button == 1) {
            float mx = ev.mouse.x, my = ev.mouse.y;
            if (tela == MENU) {
                if (dentro(mx, my, jogar)) {
                    carregarRecursosJogo(&fundo, &ani, &caldeiraoVermelho, pocoes);
                    if (!caldeiraoAzul) caldeiraoAzul = carregarBitmap("caldeirao_azul.png");
                    tela = JOGO; parte = ESCOLHER_BASE; vidas = VIDA_INICIAL;
                    popupAcerto = popupDerrota = popupConcluido = false;
                    caldeiraoAtivo = false; grimorioAberto = false; baseDespejada = 0;
                    arrastando = false; selecionada = -1; reiniciarPocoes(pocoes);
                    inicioFala = al_get_time(); etapaFala = 0; aniFalando = true;
                }
                else if (dentro(mx, my, instrucoes)) tela = INSTRUCAO;
                else if (dentro(mx, my, sair)) rodando = false;
            }
            else if (tela == INSTRUCAO) {
                if (mx >= 50 && mx <= 250 && my >= 850 && my <= 920) tela = MENU;
            }
            else if (tela == JOGO) {
                if (popupConcluido) {
                    if (dentro(mx, my, concluir)) {
                        popupConcluido = false;
                        fase2Concluida = true;
                        rodando = false; // retorna ao jogo principal apos concluir a Fase 2
                    }
                }
                else if (popupAcerto) {
                    if (dentro(mx, my, continuar)) {
                        popupAcerto = false; parte = NEUTRALIZAR; aniFalando = false;
                        baseDespejada = 0; reiniciarPocoes(pocoes);
                    }
                }
                else if (popupDerrota) {
                    if (dentro(mx, my, voltarMenu)) {
                        popupDerrota = false;
                        rodando = false; // volta ao fluxo do menu do jogo principal
                    }
                    else if (dentro(mx, my, tentarNovamente)) {
                        popupDerrota = popupAcerto = popupConcluido = false;
                        parte = ESCOLHER_BASE; vidas = VIDA_INICIAL; *vidasCompartilhadas = vidas; caldeiraoAtivo = false;
                        baseDespejada = 0; grimorioAberto = false; arrastando = false;
                        selecionada = -1; reiniciarPocoes(pocoes);
                        if (!fundo || !ani || !caldeiraoVermelho)
                            carregarRecursosJogo(&fundo, &ani, &caldeiraoVermelho, pocoes);
                        inicioFala = al_get_time(); etapaFala = 0; aniFalando = true;
                    }
                }
                else if (grimorioAberto) {
                    if ((mx >= 1390 && mx <= 1430 && my >= 160 && my <= 200) ||
                        mx < 460 || mx>1460 || my < 150 || my>850) grimorioAberto = false;
                }
                else if (dentro(mx, my, grimorio)) {
                    grimorioAberto = true; arrastando = false; selecionada = -1;
                }
                else {
                    for (int i = TOTAL_POCOES - 1;i >= 0;i--) {
                        Pocao* p = &pocoes[i];
                        if (!p->visivel || mx<p->x || mx>p->x + p->largura ||
                            my<p->y || my>p->y + p->altura) continue;

                        if (parte == ESCOLHER_BASE || parte == IDENTIFICAR_SAL) {
                            int correta = (parte == ESCOLHER_BASE) ? indiceBase : indiceSal;
                            if (i == correta) {
                                p->visivel = false;
                                if (parte == ESCOLHER_BASE) popupAcerto = true;
                                else popupConcluido = true;
                            }
                            else {
                                vidas--; *vidasCompartilhadas = vidas;
                                if (vidas <= 0) popupDerrota = true;
                            }
                        }
                        else {
                            arrastando = true; selecionada = i;
                            offsetX = mx - p->x; offsetY = my - p->y;
                        }
                        break;
                    }
                }
            }
        }

        if (ev.type == ALLEGRO_EVENT_MOUSE_AXES && tela == JOGO && arrastando &&
            selecionada >= 0 && !grimorioAberto && !popupDerrota &&
            !popupAcerto && !popupConcluido && parte == NEUTRALIZAR) {
            pocoes[selecionada].x = ev.mouse.x - offsetX;
            pocoes[selecionada].y = ev.mouse.y - offsetY;
        }

        if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP && ev.mouse.button == 1) {
            if (tela == JOGO && parte == NEUTRALIZAR && arrastando && selecionada >= 0 &&
                !grimorioAberto && !popupDerrota) {
                Pocao* p = &pocoes[selecionada];
                float cx = p->x + p->largura / 2, cy = p->y + p->altura / 2;
                if (cx >= calX1 && cx <= calX2 && cy >= calY1 && cy <= calY2) {
                    if (selecionada == indiceBase && fabsf(baseDespejada - alvo) <= 0.25f) {
                        p->visivel = false; caldeiraoAtivo = true;
                        liberarBitmap(&caldeiraoVermelho);
                        parte = IDENTIFICAR_SAL; reiniciarPocoes(pocoes);
                    }
                    else {
                        vidas--; *vidasCompartilhadas = vidas; baseDespejada = 0;
                        p->x = p->xInicial; p->y = p->yInicial;
                        if (vidas <= 0) popupDerrota = true;
                    }
                }
                else {
                    p->x = p->xInicial; p->y = p->yInicial;
                }
            }
            arrastando = false; selecionada = -1;
        }

        if (redesenhar && al_is_event_queue_empty(fila)) {
            redesenhar = false;
            if (tela == MENU) {
                al_clear_to_color(al_map_rgb(20, 15, 25));
                desenharBotao(fonte, jogar); desenharBotao(fonte, instrucoes); desenharBotao(fonte, sair);
                al_draw_text(fonte, al_map_rgb(255, 255, 255), 960, 250, ALLEGRO_ALIGN_CENTER,
                    "DESAFIO DA BRUXINHA - FASE 2");
            }
            else if (tela == INSTRUCAO) {
                al_clear_to_color(al_map_rgb(25, 15, 35));
                al_draw_text(fonte, al_map_rgb(255, 255, 255), 960, 230, ALLEGRO_ALIGN_CENTER, "INSTRUCOES - FASE 2");
                al_draw_text(fonte, al_map_rgb(255, 255, 255), 470, 330, 0, "1. Escolha KOH para neutralizar o acido sulfurico.");
                al_draw_text(fonte, al_map_rgb(255, 255, 255), 470, 390, 0, "2. Arraste KOH ao caldeirao ate atingir 4 unidades.");
                al_draw_text(fonte, al_map_rgb(255, 255, 255), 470, 450, 0, "3. Identifique o sal formado: K2SO4.");
                al_draw_text(fonte, al_map_rgb(255, 255, 255), 470, 510, 0, "4. Voce tem tres vidas. Consulte o Grimorio.");
                Botao voltar = { 50,850,250,920,"VOLTAR" }; desenharBotao(fonte, voltar);
            }
            else {
                desenharFundo(fundo);
                al_draw_text(fonte, al_map_rgb(255, 255, 255), 960, 20, ALLEGRO_ALIGN_CENTER,
                    parte == ESCOLHER_BASE ? "FASE 2 - PARTE 1: ESCOLHER A BASE" :
                    parte == NEUTRALIZAR ? "FASE 2 - PARTE 2: NEUTRALIZACAO" :
                    "FASE 2 - PARTE 3: IDENTIFICAR O SAL");

                ALLEGRO_BITMAP* caldeirao = caldeiraoAtivo ? caldeiraoAzul : caldeiraoVermelho;
                if (caldeirao) al_draw_scaled_bitmap(caldeirao, 0, 0,
                    al_get_bitmap_width(caldeirao), al_get_bitmap_height(caldeirao),
                    calX1, calY1, calX2 - calX1, calY2 - calY1, 0);
                else al_draw_filled_rectangle(calX1, calY1, calX2, calY2,
                    caldeiraoAtivo ? al_map_rgb(0, 0, 255) : al_map_rgb(255, 0, 0));

                if (parte == NEUTRALIZAR) desenharMedidor(fonte, baseDespejada, alvo);
                for (int i = 0;i < TOTAL_POCOES;i++) if (pocoes[i].visivel) {
                    Pocao* p = &pocoes[i];
                    if (p->imagem) al_draw_scaled_bitmap(p->imagem, 0, 0,
                        al_get_bitmap_width(p->imagem), al_get_bitmap_height(p->imagem),
                        p->x, p->y, p->largura, p->altura, 0);
                    else {
                        al_draw_filled_rectangle(p->x, p->y, p->x + p->largura, p->y + p->altura,
                            al_map_rgb(120, 80, 180));
                        al_draw_text(fonte, al_map_rgb(255, 255, 255), p->x + p->largura / 2,
                            p->y + p->altura / 2, ALLEGRO_ALIGN_CENTER, p->formula);
                    }
                }
                desenharCoracoes(vidas);
                if (ani) al_draw_scaled_bitmap(ani, 0, 0, al_get_bitmap_width(ani),
                    al_get_bitmap_height(ani), 20, 680, 220, 270, 0);

                if (parte == ESCOLHER_BASE && aniFalando) {
                    al_draw_filled_rectangle(250, 750, 850, 830, al_map_rgb(255, 255, 240));
                    al_draw_rectangle(250, 750, 850, 830, al_map_rgb(80, 40, 20), 3);
                    al_draw_text(fonte, al_map_rgb(40, 20, 10), 265, 770, 0,
                        etapaFala == 0 ? "Sua missao: neutralizar o acido sulfurico!" :
                        "Consulte o Grimorio e escolha a base KOH.");
                }
                else if (parte == IDENTIFICAR_SAL && !popupConcluido) {
                    al_draw_filled_rectangle(250, 735, 860, 845, al_map_rgb(255, 255, 240));
                    al_draw_rectangle(250, 735, 860, 845, al_map_rgb(80, 40, 20), 3);
                    al_draw_text(fonte, al_map_rgb(40, 20, 10), 265, 755, 0, "Observe os ions que vieram do acido");
                    al_draw_text(fonte, al_map_rgb(40, 20, 10), 265, 780, 0, "e da base. Qual sal eles formam?");
                }
                desenharBotao(fonte, grimorio);
                if (grimorioAberto) desenharGrimorio(fonte);

                if (popupAcerto || popupDerrota || popupConcluido) {
                    al_draw_filled_rectangle(0, 0, LARGURA_TELA, ALTURA_TELA, al_map_rgba(0, 0, 0, 190));
                    al_draw_filled_rectangle(400, 290, 1520, 710, al_map_rgb(45, 25, 55));
                    al_draw_rectangle(400, 290, 1520, 710, al_map_rgb(180, 140, 200), 5);
                    if (popupAcerto) {
                        al_draw_text(fonte, al_map_rgb(150, 255, 150), 960, 390, ALLEGRO_ALIGN_CENTER,
                            "Correto! KOH e a base que neutraliza H2SO4.");
                        al_draw_text(fonte, al_map_rgb(255, 255, 255), 960, 450, ALLEGRO_ALIGN_CENTER,
                            "Agora despeje a quantidade correta no caldeirao.");
                        desenharBotao(fonte, continuar);
                    }
                    else if (popupDerrota) {
                        al_draw_text(fonte, al_map_rgb(255, 120, 120), 960, 380, ALLEGRO_ALIGN_CENTER, "FIM DE JOGO!");
                        al_draw_text(fonte, al_map_rgb(255, 255, 255), 960, 440, ALLEGRO_ALIGN_CENTER, "Voce ficou sem vidas.");
                        desenharBotao(fonte, voltarMenu); desenharBotao(fonte, tentarNovamente);
                    }
                    else {
                        al_draw_text(fonte, al_map_rgb(150, 255, 150), 960, 370, ALLEGRO_ALIGN_CENTER,
                            "PARABENS! Voce descobriu o sal formado!");
                        al_draw_text(fonte, al_map_rgb(255, 255, 255), 960, 430, ALLEGRO_ALIGN_CENTER,
                            "H2SO4 + 2KOH -> K2SO4 + 2H2O");
                        al_draw_text(fonte, al_map_rgb(255, 255, 255), 960, 480, ALLEGRO_ALIGN_CENTER,
                            "O sal formado e o sulfato de potassio (K2SO4).");
                        desenharBotao(fonte, concluir);
                    }
                }
            }
            al_flip_display();
        }
    }

    *vidasCompartilhadas = vidas;
    liberarBitmap(&fundo); liberarBitmap(&ani);
    liberarBitmap(&caldeiraoVermelho); liberarBitmap(&caldeiraoAzul);
    liberarPocoes(pocoes);
    if (janelaFechada) return -1;
    return fase2Concluida ? 1 : 0;
}
