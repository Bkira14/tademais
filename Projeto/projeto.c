#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include <locale.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_font.h>
#include "fase2.h"

// Estrutura das Pocoes
typedef struct {
    float x, y, xInicial, yInicial, largura, altura;
    ALLEGRO_BITMAP* imagem;
    bool visivel;
} Pocao;

typedef struct {
    float x1, y1, x2, y2;
} Retangulo;

typedef struct {
    float x1, y1, x2, y2;
    char texto[30];
} Botao;

typedef enum {
    MENU, JOGO, INSTRUCAO
} Tela;

// Helpers para carregar e liberar bitmaps com seguranca
static ALLEGRO_BITMAP* carregarBitmapSeguro(const char* caminho) {
    ALLEGRO_BITMAP* bmp = al_load_bitmap(caminho);
    if (!bmp) {
        printf("Nao foi possivel carregar %s\n", caminho);
    }
    return bmp;
}

static void liberarBitmapSeguro(ALLEGRO_BITMAP** bmp) {
    if (bmp && *bmp) {
        al_destroy_bitmap(*bmp);
        *bmp = NULL;
    }
}

// Desenhar botoes
void desenharBotao(ALLEGRO_FONT* fonte, Botao b) {
    al_draw_filled_rectangle(b.x1, b.y1, b.x2, b.y2,
        al_map_rgb(65, 35, 80));
    al_draw_rectangle(b.x1, b.y1, b.x2, b.y2,
        al_map_rgb(180, 140, 200), 3);
    al_draw_text(fonte, al_map_rgb(255, 255, 255),
        (b.x1 + b.x2) / 2, (b.y1 + b.y2) / 2 - 12,
        ALLEGRO_ALIGN_CENTER, b.texto);
}

// Verificar clique no botao
bool clicouBotao(Botao b, float x, float y) {
    return x >= b.x1 && x <= b.x2 &&
        y >= b.y1 && y <= b.y2;
}

// Desenhar imagem de fundo
void desenharFundo(ALLEGRO_BITMAP* img, int largura, int altura) {
    if (img) {
        al_draw_scaled_bitmap(img, 0, 0,
            al_get_bitmap_width(img), al_get_bitmap_height(img),
            0, 0, largura, altura, 0);
    }
    else {
        al_clear_to_color(al_map_rgb(20, 15, 25));
    }
}

// Reiniciar posicao das pocoes
void reiniciarPocoes(Pocao pocoes[], int total) {
    for (int i = 0; i < total; i++) {
        pocoes[i].x = pocoes[i].xInicial;
        pocoes[i].y = pocoes[i].yInicial;
        pocoes[i].visivel = true;
    }
}

// Desenhar Medidor Magico na lateral do caldeirao
void desenharMedidorMagico(ALLEGRO_FONT* fonte, float x, float y,
    float largura, float altura, float unidadesAcido,
    float unidadesBaseAtual, float unidadesBaseAlvo, float capacidadeMax) {

    // Painel de fundo do medidor
    al_draw_filled_rectangle(x - 25, y - 55, x + largura + 75, y + altura + 45,
        al_map_rgba(25, 15, 38, 225));
    al_draw_rectangle(x - 25, y - 55, x + largura + 75, y + altura + 45,
        al_map_rgb(180, 140, 200), 3);

    al_draw_text(fonte, al_map_rgb(230, 200, 255),
        x + (largura + 50) / 2 - 12, y - 42, ALLEGRO_ALIGN_CENTER,
        "MEDIDOR MAGICO");

    char infoAcido[40];
    snprintf(infoAcido, sizeof(infoAcido), "Acido: %.0f un.", unidadesAcido);
    al_draw_text(fonte, al_map_rgb(255, 130, 130),
        x + (largura + 50) / 2 - 12, y - 24, ALLEGRO_ALIGN_CENTER, infoAcido);

    // Tubo do medidor
    al_draw_filled_rectangle(x, y, x + largura, y + altura,
        al_map_rgb(35, 25, 45));

    // Preenchimento proporcional da base despejada
    float proporcao = unidadesBaseAtual / capacidadeMax;
    if (proporcao > 1.0f) proporcao = 1.0f;
    if (proporcao < 0.0f) proporcao = 0.0f;

    float alturaPreenchida = altura * proporcao;
    float diferenca = fabsf(unidadesBaseAtual - unidadesBaseAlvo);

    ALLEGRO_COLOR corLiquido;
    if (unidadesBaseAtual < unidadesBaseAlvo - 0.25f) {
        corLiquido = al_map_rgb(240, 180, 50); // Insuficiente (amarelo)
    }
    else if (diferenca <= 0.25f) {
        corLiquido = al_map_rgb(70, 220, 130); // Proporcao ideal (verde)
    }
    else {
        corLiquido = al_map_rgb(235, 75, 75);  // Excesso (vermelho)
    }

    if (alturaPreenchida > 0) {
        al_draw_filled_rectangle(x + 2, y + altura - alturaPreenchida,
            x + largura - 2, y + altura - 2, corLiquido);
    }

    // Contorno do tubo
    al_draw_rectangle(x, y, x + largura, y + altura,
        al_map_rgb(210, 185, 230), 3);

    // Marcacoes das unidades (0 ate capacidadeMax)
    int totalMarcas = (int)capacidadeMax;
    for (int u = 1; u <= totalMarcas; u++) {
        float yMarca = y + altura - (altura * ((float)u / capacidadeMax));
        al_draw_line(x - 6, yMarca, x + largura + 6, yMarca,
            al_map_rgb(200, 200, 200), 1);

        char labelUn[16];
        snprintf(labelUn, sizeof(labelUn), "%d un", u);
        al_draw_text(fonte, al_map_rgb(220, 220, 220),
            x + largura + 12, yMarca - 4, 0, labelUn);
    }

    // Linha tracejada/destaque da proporcao estequiometrica alvo
    float yAlvo = y + altura - (altura * (unidadesBaseAlvo / capacidadeMax));
    al_draw_line(x - 10, yAlvo, x + largura + 10, yAlvo,
        al_map_rgb(100, 255, 160), 3);

    // Leitura numerica atual na base do medidor
    char textoAtual[40];
    snprintf(textoAtual, sizeof(textoAtual), "Base: %.1f / %.0f",
        unidadesBaseAtual, unidadesBaseAlvo);
    al_draw_text(fonte, al_map_rgb(255, 255, 255),
        x + (largura + 50) / 2 - 12, y + altura + 16, ALLEGRO_ALIGN_CENTER,
        textoAtual);
}

// Desenhar Grimorio
void desenharGrimorio(ALLEGRO_FONT* fonte) {
    ALLEGRO_COLOR corTexto = al_map_rgb(65, 35, 20);
    ALLEGRO_COLOR corLinha = al_map_rgb(145, 112, 75);
    ALLEGRO_COLOR corTitulo = al_map_rgb(80, 42, 25);

    // Fundo escuro atras do grimorio
    al_draw_filled_rectangle(0, 0, 1920, 1000,
        al_map_rgba(0, 0, 0, 180));

    // Paginas do grimorio
    al_draw_filled_rectangle(460, 150, 1460, 850,
        al_map_rgb(218, 190, 135));
    al_draw_rectangle(460, 150, 1460, 850,
        al_map_rgb(75, 40, 20), 8);

    // Divisao entre as paginas
    al_draw_line(960, 165, 960, 835,
        al_map_rgb(110, 75, 40), 4);

    // Botao fechar
    al_draw_filled_rectangle(1390, 160, 1430, 200,
        al_map_rgb(130, 35, 35));
    al_draw_text(fonte, al_map_rgb(255, 255, 255),
        1410, 168, ALLEGRO_ALIGN_CENTER, "X");

    // Titulos das paginas
    al_draw_text(fonte, corTitulo, 710, 205, ALLEGRO_ALIGN_CENTER,
        "GRIMORIO DE QUIMICA");
    al_draw_text(fonte, corTitulo, 1210, 205, ALLEGRO_ALIGN_CENTER,
        "ANOTACOES DA BRUXA");

    // PAGINA ESQUERDA - TABELA COMPARATIVA
    al_draw_text(fonte, corTexto, 485, 245, 0,
        "TABELA COMPARATIVA DOS COMPOSTOS");

    // Cabecalho
    al_draw_text(fonte, corTexto, 485, 275, 0, "Composto");
    al_draw_text(fonte, corTexto, 575, 275, 0, "pH");
    al_draw_text(fonte, corTexto, 635, 275, 0, "OH-?");
    al_draw_text(fonte, corTexto, 730, 275, 0, "Conduz?");
    al_draw_line(480, 292, 940, 292, corLinha, 1);

    // HCl
    al_draw_text(fonte, corTexto, 485, 305, 0, "HCl");
    al_draw_text(fonte, corTexto, 575, 305, 0, "0 a 2");
    al_draw_text(fonte, corTexto, 635, 305, 0, "Nao");
    al_draw_text(fonte, corTexto, 730, 305, 0, "Sim, em agua");
    al_draw_line(480, 325, 940, 325, corLinha, 1);

    // NaOH
    al_draw_text(fonte, corTexto, 485, 338, 0, "NaOH");
    al_draw_text(fonte, corTexto, 575, 338, 0, "13 a 14");
    al_draw_text(fonte, corTexto, 635, 338, 0, "Sim");
    al_draw_text(fonte, corTexto, 730, 338, 0, "Sim, em agua");
    al_draw_line(480, 358, 940, 358, corLinha, 1);

    // NaCl
    al_draw_text(fonte, corTexto, 485, 371, 0, "NaCl");
    al_draw_text(fonte, corTexto, 575, 371, 0, "7");
    al_draw_text(fonte, corTexto, 635, 371, 0, "Nao");
    al_draw_text(fonte, corTexto, 730, 371, 0, "Dissolvido/fundido");
    al_draw_line(480, 391, 940, 391, corLinha, 1);

    // CO2
    al_draw_text(fonte, corTexto, 485, 404, 0, "CO2");
    al_draw_text(fonte, corTexto, 575, 404, 0, "5,6*");
    al_draw_text(fonte, corTexto, 635, 404, 0, "Nao");
    al_draw_text(fonte, corTexto, 730, 404, 0, "Nao, puro");
    al_draw_line(480, 424, 940, 424, corLinha, 1);

    // H2SO4
    al_draw_text(fonte, corTexto, 485, 437, 0, "H2SO4");
    al_draw_text(fonte, corTexto, 575, 437, 0, "0 a 1");
    al_draw_text(fonte, corTexto, 635, 437, 0, "Nao");
    al_draw_text(fonte, corTexto, 730, 437, 0, "Sim, em agua");
    al_draw_line(480, 457, 940, 457, corLinha, 1);

    // PAGINA ESQUERDA - RESUMO DA TABELA PERIODICA
    al_draw_text(fonte, corTexto, 485, 555, 0,
        "RESUMO DAS FAMILIAS DA TABELA PERIODICA");
    al_draw_text(fonte, corTexto, 485, 585, 0, "Elemento");
    al_draw_text(fonte, corTexto, 585, 585, 0, "Simbolo");
    al_draw_text(fonte, corTexto, 675, 585, 0, "Classificacao");
    al_draw_text(fonte, corTexto, 865, 585, 0, "Grupo");
    al_draw_line(480, 602, 940, 602, corLinha, 1);

    al_draw_text(fonte, corTexto, 485, 612, 0, "Hidrogenio");
    al_draw_text(fonte, corTexto, 585, 612, 0, "H");
    al_draw_text(fonte, corTexto, 675, 612, 0, "Nao metal");
    al_draw_text(fonte, corTexto, 865, 612, 0, "1");
    al_draw_line(480, 632, 940, 632, corLinha, 1);

    al_draw_text(fonte, corTexto, 485, 642, 0, "Sodio");
    al_draw_text(fonte, corTexto, 585, 642, 0, "Na");
    al_draw_text(fonte, corTexto, 675, 642, 0, "Metal alcalino");
    al_draw_text(fonte, corTexto, 865, 642, 0, "1");
    al_draw_line(480, 662, 940, 662, corLinha, 1);

    al_draw_text(fonte, corTexto, 485, 672, 0, "Carbono");
    al_draw_text(fonte, corTexto, 585, 672, 0, "C");
    al_draw_text(fonte, corTexto, 675, 672, 0, "Ametal");
    al_draw_text(fonte, corTexto, 865, 672, 0, "14");
    al_draw_line(480, 692, 940, 692, corLinha, 1);

    al_draw_text(fonte, corTexto, 485, 702, 0, "Oxigenio");
    al_draw_text(fonte, corTexto, 585, 702, 0, "O");
    al_draw_text(fonte, corTexto, 675, 702, 0, "Ametal");
    al_draw_text(fonte, corTexto, 865, 702, 0, "16");
    al_draw_line(480, 722, 940, 722, corLinha, 1);

    al_draw_text(fonte, corTexto, 485, 732, 0, "Enxofre");
    al_draw_text(fonte, corTexto, 585, 732, 0, "S");
    al_draw_text(fonte, corTexto, 675, 732, 0, "Ametal");
    al_draw_text(fonte, corTexto, 865, 732, 0, "16");
    al_draw_line(480, 752, 940, 752, corLinha, 1);

    al_draw_text(fonte, corTexto, 485, 762, 0, "Cloro");
    al_draw_text(fonte, corTexto, 585, 762, 0, "Cl");
    al_draw_text(fonte, corTexto, 675, 762, 0, "Ametal");
    al_draw_text(fonte, corTexto, 865, 762, 0, "17");

    // PAGINA DIREITA - ANOTACOES DA BRUXA
    al_draw_text(fonte, corTitulo, 1210, 245, ALLEGRO_ALIGN_CENTER,
        "CARACTERISTICAS DAS BASES E SAIS");

    // 1 - Presenca de hidroxila
    al_draw_text(fonte, corTexto, 990, 285, 0,
        "1. PRESENCA DE HIDROXILA");
    al_draw_text(fonte, corTexto, 990, 310, 0,
        "Bases apresentam OH- ligado a cation");
    al_draw_text(fonte, corTexto, 990, 330, 0,
        "metalico ou NH4+; pH maior que 7.");

    // 2 - Formacao de sais na neutralizacao
    al_draw_text(fonte, corTexto, 990, 370, 0,
        "2. COMO OS SAIS SAO FORMADOS");
    al_draw_text(fonte, corTexto, 990, 395, 0,
        "Acido + Base -> Sal + Agua");
    al_draw_text(fonte, corTexto, 990, 415, 0,
        "O cation da base (ex: Na+) une-se ao");
    al_draw_text(fonte, corTexto, 990, 435, 0,
        "anion do acido (ex: Cl-), formando");
    al_draw_text(fonte, corTexto, 990, 455, 0,
        "um sal (ex: NaCl) e H+ + OH- -> H2O.");

    // 3 - Condutividade
    al_draw_text(fonte, corTexto, 990, 495, 0,
        "3. CONDUTIVIDADE E IONIZACAO");
    al_draw_text(fonte, corTexto, 990, 520, 0,
        "Sais dissolvidos ou fundidos liberam");
    al_draw_text(fonte, corTexto, 990, 540, 0,
        "ions e conduzem corrente eletrica.");

    // Resumo visual das caracteristicas de acidos, bases e estequiometria
    al_draw_line(985, 620, 1440, 620, corLinha, 1);
    al_draw_text(fonte, corTitulo, 990, 642, 0,
        "LEMBRETE DA BRUXA");
    al_draw_text(fonte, corTexto, 990, 672, 0,
        "Acidos: aumentam H+ em solucao (pH < 7).");
    al_draw_text(fonte, corTexto, 990, 698, 0,
        "Bases: aumentam OH- em solucao (pH > 7).");
    al_draw_text(fonte, corTexto, 990, 732, 0,
        "PROPORCAO ESTEQUIOMETRICA:");
    al_draw_text(fonte, corTexto, 990, 756, 0,
        "1 unidade de acido exige 2 unidades de");
    al_draw_text(fonte, corTexto, 990, 778, 0,
        "base para neutralizacao completa.");
}

// Gerenciamento de memoria conforme a tela e etapa
static void carregarRecursosMenu(ALLEGRO_BITMAP** fundoMenu) {
    if (!*fundoMenu) {
        *fundoMenu = carregarBitmapSeguro("menu.png");
    }
}

static void liberarRecursosMenu(ALLEGRO_BITMAP** fundoMenu) {
    liberarBitmapSeguro(fundoMenu);
}

static void liberarPocoes(Pocao pocoes[], int total) {
    for (int i = 0; i < total; i++) {
        liberarBitmapSeguro(&pocoes[i].imagem);
    }
}

static void carregarRecursosJogoBase(ALLEGRO_BITMAP** fundoJogo,
    ALLEGRO_BITMAP** imgCaldeiraoVermelho, ALLEGRO_BITMAP** imagemAni,
    Pocao pocoes[], int total) {

    if (!*fundoJogo) *fundoJogo = carregarBitmapSeguro("fundo.png");
    if (!*imgCaldeiraoVermelho) *imgCaldeiraoVermelho = carregarBitmapSeguro("caldeirao_vermelho.png");
    if (!*imagemAni) *imagemAni = carregarBitmapSeguro("ani.png");

    if (total >= 5) {
        if (!pocoes[0].imagem) pocoes[0].imagem = carregarBitmapSeguro("pocao_HCl.png");
        if (!pocoes[1].imagem) pocoes[1].imagem = carregarBitmapSeguro("pocao_NaOH.png");
        if (!pocoes[2].imagem) pocoes[2].imagem = carregarBitmapSeguro("pocao_NaCl.png");
        if (!pocoes[3].imagem) pocoes[3].imagem = carregarBitmapSeguro("pocao_CO2.png");
        if (!pocoes[4].imagem) pocoes[4].imagem = carregarBitmapSeguro("pocao_H2SO4.png");
    }
}

static void liberarRecursosJogo(ALLEGRO_BITMAP** fundoJogo,
    ALLEGRO_BITMAP** imgCaldeiraoVermelho, ALLEGRO_BITMAP** imgCaldeiraoAzul,
    ALLEGRO_BITMAP** imagemAni, Pocao pocoes[], int total) {

    liberarBitmapSeguro(fundoJogo);
    liberarBitmapSeguro(imgCaldeiraoVermelho);
    liberarBitmapSeguro(imgCaldeiraoAzul);
    liberarBitmapSeguro(imagemAni);
    liberarPocoes(pocoes, total);
}

int main() {
    setlocale(LC_ALL, "");

    if (!al_init()) {
        printf("Erro ao inicializar Allegro.\n");
        return 1;
    }
    if (!al_install_mouse()) {
        printf("Erro ao inicializar o mouse.\n");
        return 1;
    }

    al_init_primitives_addon();
    al_init_image_addon();
    al_init_font_addon();

    const int larguraTela = 1920, alturaTela = 1000;
    ALLEGRO_DISPLAY* display = al_create_display(larguraTela, alturaTela);
    if (!display) {
        printf("Erro ao criar a janela.\n");
        return 1;
    }

    // Ponteiros gerenciados sob demanda (iniciam em NULL)
    ALLEGRO_BITMAP* fundoMenu = NULL;
    ALLEGRO_BITMAP* fundoJogo = NULL;
    ALLEGRO_BITMAP* imgCaldeiraoVermelho = NULL;
    ALLEGRO_BITMAP* imgCaldeiraoAzul = NULL;
    ALLEGRO_BITMAP* imagemAni = NULL;

    ALLEGRO_FONT* fonte = al_create_builtin_font();
    ALLEGRO_TIMER* timer = al_create_timer(1.0 / 60.0);
    ALLEGRO_EVENT_QUEUE* fila = al_create_event_queue();

    al_register_event_source(fila, al_get_display_event_source(display));
    al_register_event_source(fila, al_get_mouse_event_source());
    al_register_event_source(fila, al_get_timer_event_source(timer));

    // Botoes do Menu
    Botao jogar = { 760, 400, 1160, 480, "JOGAR" };
    Botao instrucao = { 760, 510, 1160, 590, "INSTRUCOES" };
    Botao sair = { 760, 620, 1160, 700, "SAIR" };
    Botao botaoGrimorio = { 1650, 850, 1850, 950, "GRIMORIO" };

    Tela telaAtual = MENU;
    carregarRecursosMenu(&fundoMenu);

    // Botoes dos pop-ups
    Botao voltarMenu = { 650, 570, 920, 650, "VOLTAR AO MENU" };
    Botao tentarNovamente = { 1000, 570, 1270, 650, "TENTAR NOVAMENTE" };
    Botao continuarNeutralizacao = { 825, 570, 1095, 650, "CONTINUAR" };
    Botao concluirFase1 = { 800, 570, 1120, 650, "CONCLUIR FASE 1" };

    // Controle dos pop-ups e das etapas da fase
    bool popupDerrota = false;
    bool popupAcertoPocao = false;
    bool popupSalConcluido = false;
    int fase = 1;
    int parteFase1 = 1; // 1: escolher base | 2: neutralizar no medidor | 3: identificar sal formado

    // Caldeirao
    Retangulo ret = { 450, 450, 1450, 980 };
    bool caldeiraoAtivo = false;

    // Configuracao das 5 pocoes (imagens carregadas sob demanda)
    Pocao pocoes[5] = {
        { 220, 20, 220, 20, 120, 150, NULL, true },
        { 90, 195, 90, 195, 120, 150, NULL, true },
        { 290, 345, 290, 345, 120, 150, NULL, true },
        { 1530, 25, 1530, 25, 120, 150, NULL, true },
        { 1680, 195, 1680, 195, 120, 150, NULL, true }
    };

    int totalPocoes = 5;
    int pocaoCorreta = 1;
    int pocaoSalCorreto = 2; // NaCl
    int vidas = 3;
    bool grimorioAberto = false;
    bool arrastando = false;
    int pocaoSelecionada = -1;
    float offsetX = 0, offsetY = 0;

    // Controle do Medidor Magico (proporcao estequiometrica: 1 un. acido -> 2 un. base)
    float unidadesAcido = 2.0f;       // Caldeirao possui 2 unidades de acido
    float razaoBasePorAcido = 2.0f;   // 1 unidade de acido exige 2 unidades de base
    float unidadesBaseAlvo = unidadesAcido * razaoBasePorAcido; // 4 unidades de base
    float capacidadeMaxMedidor = 6.0f;
    float unidadesBaseDespejada = 0.0f;
    bool despejandoNoCaldeirao = false;
    float velocidadeDespejo = 1.6f / 60.0f; // 1.6 unidades por segundo

    // Controle do tempo e das etapas de fala da Ani
    double tempoInicioFala = 0;
    int etapaFalaAni = 0;
    bool aniFalando = true;

    bool estaRodando = true;
    bool redesenhar = true;

    al_start_timer(timer);

    while (estaRodando) {
        ALLEGRO_EVENT evento;
        al_wait_for_event(fila, &evento);

        if (evento.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            estaRodando = false;
        }
        else if (evento.type == ALLEGRO_EVENT_TIMER) {
            redesenhar = true;

            if (telaAtual == JOGO && parteFase1 == 1 && aniFalando) {
                double tempoDecorrido = al_get_time() - tempoInicioFala;

                if (tempoDecorrido >= 15.0) {
                    aniFalando = false;
                }
                else if (tempoDecorrido >= 5.0) {
                    etapaFalaAni = 1;
                }
            }

            // Encher o medidor magico enquanto a pocao correta esta sendo arrastada sobre o caldeirao
            if (telaAtual == JOGO && fase == 1 && parteFase1 == 2 &&
                !grimorioAberto && !popupDerrota && !popupAcertoPocao &&
                !popupSalConcluido &&
                arrastando && pocaoSelecionada == pocaoCorreta) {

                float cx = pocoes[pocaoSelecionada].x +
                    pocoes[pocaoSelecionada].largura / 2;
                float cy = pocoes[pocaoSelecionada].y +
                    pocoes[pocaoSelecionada].altura / 2;

                if (cx >= ret.x1 && cx <= ret.x2 &&
                    cy >= ret.y1 && cy <= ret.y2) {
                    despejandoNoCaldeirao = true;
                    unidadesBaseDespejada += velocidadeDespejo;
                    if (unidadesBaseDespejada > capacidadeMaxMedidor) {
                        unidadesBaseDespejada = capacidadeMaxMedidor;
                    }
                }
                else {
                    despejandoNoCaldeirao = false;
                }
            }
            else {
                despejandoNoCaldeirao = false;
            }
        }

        // CLIQUES DO MOUSE
        if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
            evento.mouse.button == 1) {

            float mouseX = evento.mouse.x;
            float mouseY = evento.mouse.y;

            if (telaAtual == MENU) {
                if (clicouBotao(jogar, mouseX, mouseY)) {
                    liberarRecursosMenu(&fundoMenu);
                    carregarRecursosJogoBase(&fundoJogo, &imgCaldeiraoVermelho,
                        &imagemAni, pocoes, totalPocoes);
                    liberarBitmapSeguro(&imgCaldeiraoAzul);

                    telaAtual = JOGO;
                    vidas = 3;
                    fase = 1;
                    parteFase1 = 1;
                    popupDerrota = false;
                    popupAcertoPocao = false;
                    popupSalConcluido = false;
                    caldeiraoAtivo = false;
                    grimorioAberto = false;
                    arrastando = false;
                    pocaoSelecionada = -1;
                    unidadesBaseDespejada = 0.0f;
                    despejandoNoCaldeirao = false;
                    reiniciarPocoes(pocoes, totalPocoes);

                    tempoInicioFala = al_get_time();
                    etapaFalaAni = 0;
                    aniFalando = true;
                }
                else if (clicouBotao(instrucao, mouseX, mouseY)) {
                    telaAtual = INSTRUCAO;
                }
                else if (clicouBotao(sair, mouseX, mouseY)) {
                    estaRodando = false;
                }
            }
            else if (telaAtual == INSTRUCAO) {
                if (mouseX >= 50 && mouseX <= 250 &&
                    mouseY >= 850 && mouseY <= 920) {
                    telaAtual = MENU;
                }
            }
            else if (telaAtual == JOGO) {

                // POP-UP DE CONCLUSAO DA IDENTIFICACAO DO SAL (FIM DA FASE 1)
                if (popupSalConcluido) {
                    if (clicouBotao(concluirFase1, mouseX, mouseY)) {
                        popupSalConcluido = false;
                        // Libera os recursos da Fase 1 antes de carregar a Fase 2.
                        // Assim evitamos manter as duas fases carregadas ao mesmo tempo.
                        liberarRecursosJogo(&fundoJogo, &imgCaldeiraoVermelho,
                            &imgCaldeiraoAzul, &imagemAni, pocoes, totalPocoes);

                        // Executa a Fase 2 usando a mesma janela, fila, timer e fonte.
                        // As vidas sao compartilhadas entre as duas fases.
                        int resultadoFase2 = executarFase2(display, fila, timer, fonte, &vidas);
                        if (resultadoFase2 < 0) estaRodando = false;

                        carregarRecursosMenu(&fundoMenu);
                        telaAtual = MENU;
                        caldeiraoAtivo = false;
                        parteFase1 = 1;
                        popupDerrota = false;
                        popupAcertoPocao = false;
                        popupSalConcluido = false;
                        vidas = 3;
                        unidadesBaseDespejada = 0.0f;
                        reiniciarPocoes(pocoes, totalPocoes);
                    }
                }

                // POP-UP DE ACERTO DA POCAO: avanca para a segunda parte da fase 1 mantendo as pocoes
                else if (popupAcertoPocao) {
                    if (clicouBotao(continuarNeutralizacao, mouseX, mouseY)) {
                        popupAcertoPocao = false;
                        parteFase1 = 2;
                        aniFalando = false;
                        grimorioAberto = false;
                        arrastando = false;
                        pocaoSelecionada = -1;
                        unidadesBaseDespejada = 0.0f;
                        despejandoNoCaldeirao = false;

                        // Garante que as imagens das pocoes e da Ani estejam carregadas para a parte 2
                        carregarRecursosJogoBase(&fundoJogo, &imgCaldeiraoVermelho,
                            &imagemAni, pocoes, totalPocoes);
                        reiniciarPocoes(pocoes, totalPocoes);

                        // Carrega o caldeirao azul apenas quando entra na etapa de neutralizacao
                        if (!imgCaldeiraoAzul) {
                            imgCaldeiraoAzul = carregarBitmapSeguro("caldeirao_azul.png");
                        }
                    }
                }

                // POP-UP DE DERROTA: somente os botoes podem ser clicados
                else if (popupDerrota) {
                    if (clicouBotao(voltarMenu, mouseX, mouseY)) {
                        liberarRecursosJogo(&fundoJogo, &imgCaldeiraoVermelho,
                            &imgCaldeiraoAzul, &imagemAni, pocoes, totalPocoes);
                        carregarRecursosMenu(&fundoMenu);

                        popupDerrota = false;
                        popupAcertoPocao = false;
                        popupSalConcluido = false;
                        telaAtual = MENU;
                        caldeiraoAtivo = false;
                        parteFase1 = 1;
                        vidas = 3;
                        unidadesBaseDespejada = 0.0f;
                        despejandoNoCaldeirao = false;
                        reiniciarPocoes(pocoes, totalPocoes);
                    }
                    else if (clicouBotao(tentarNovamente, mouseX, mouseY)) {
                        liberarBitmapSeguro(&imgCaldeiraoAzul);
                        carregarRecursosJogoBase(&fundoJogo, &imgCaldeiraoVermelho,
                            &imagemAni, pocoes, totalPocoes);

                        popupDerrota = false;
                        popupAcertoPocao = false;
                        popupSalConcluido = false;
                        vidas = 3;
                        caldeiraoAtivo = false;
                        parteFase1 = 1;
                        grimorioAberto = false;
                        arrastando = false;
                        pocaoSelecionada = -1;
                        unidadesBaseDespejada = 0.0f;
                        despejandoNoCaldeirao = false;
                        reiniciarPocoes(pocoes, totalPocoes);

                        tempoInicioFala = al_get_time();
                        etapaFalaAni = 0;
                        aniFalando = true;
                    }
                }

                // Funcionamento normal do jogo
                else if (grimorioAberto) {
                    // Fecha o Grimorio pelo botao X ou clicando fora do livro
                    if ((mouseX >= 1390 && mouseX <= 1430 &&
                        mouseY >= 160 && mouseY <= 200) ||
                        mouseX < 460 || mouseX > 1460 ||
                        mouseY < 150 || mouseY > 850) {
                        grimorioAberto = false;
                    }
                }
                else if (clicouBotao(botaoGrimorio, mouseX, mouseY)) {
                    grimorioAberto = true;
                    arrastando = false;
                    pocaoSelecionada = -1;
                }
                else {
                    for (int i = totalPocoes - 1; i >= 0; i--) {
                        if (!pocoes[i].visivel) continue;

                        if (mouseX >= pocoes[i].x &&
                            mouseX <= pocoes[i].x + pocoes[i].largura &&
                            mouseY >= pocoes[i].y &&
                            mouseY <= pocoes[i].y + pocoes[i].altura) {

                            // Parte 1: clique escolhe a base correta sem arrastar
                            if (fase == 1 && parteFase1 == 1) {
                                if (i == pocaoCorreta) {
                                    pocoes[i].visivel = false;
                                    popupAcertoPocao = true;
                                    grimorioAberto = false;
                                    arrastando = false;
                                    pocaoSelecionada = -1;
                                }
                                else {
                                    liberarBitmapSeguro(&pocoes[i].imagem);
                                    vidas--;
                                    if (vidas <= 0) {
                                        popupDerrota = true;
                                        grimorioAberto = false;
                                        arrastando = false;
                                    }
                                }
                            }
                            // Parte 3: clique escolhe a formula do sal formado na neutralizacao
                            else if (fase == 1 && parteFase1 == 3) {
                                if (i == pocaoSalCorreto) {
                                    pocoes[i].visivel = false;
                                    popupSalConcluido = true;
                                    grimorioAberto = false;
                                    arrastando = false;
                                    pocaoSelecionada = -1;
                                }
                                else {
                                    liberarBitmapSeguro(&pocoes[i].imagem);
                                    vidas--;
                                    if (vidas <= 0) {
                                        popupDerrota = true;
                                        grimorioAberto = false;
                                        arrastando = false;
                                    }
                                }
                            }
                            // Parte 2 (e demais): arraste ate o caldeirao
                            else {
                                arrastando = true;
                                pocaoSelecionada = i;
                                offsetX = mouseX - pocoes[i].x;
                                offsetY = mouseY - pocoes[i].y;
                            }
                            break;
                        }
                    }
                }
            }
        }

        // MOVIMENTACAO DAS POCOES (apenas quando ha arraste ativo na parte 2)
        if (evento.type == ALLEGRO_EVENT_MOUSE_AXES &&
            telaAtual == JOGO && !grimorioAberto &&
            !popupDerrota && !popupAcertoPocao && !popupSalConcluido &&
            !(fase == 1 && (parteFase1 == 1 || parteFase1 == 3)) &&
            arrastando && pocaoSelecionada != -1) {

            pocoes[pocaoSelecionada].x = evento.mouse.x - offsetX;
            pocoes[pocaoSelecionada].y = evento.mouse.y - offsetY;
        }

        // SOLTAR POCAO NO CALDEIRAO
        if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP &&
            evento.mouse.button == 1) {

            if (telaAtual == JOGO && !grimorioAberto &&
                !popupDerrota && !popupAcertoPocao && !popupSalConcluido &&
                !(fase == 1 && (parteFase1 == 1 || parteFase1 == 3)) &&
                arrastando && pocaoSelecionada != -1) {

                float cx = pocoes[pocaoSelecionada].x +
                    pocoes[pocaoSelecionada].largura / 2;
                float cy = pocoes[pocaoSelecionada].y +
                    pocoes[pocaoSelecionada].altura / 2;

                if (cx >= ret.x1 && cx <= ret.x2 &&
                    cy >= ret.y1 && cy <= ret.y2) {

                    if (pocaoSelecionada == pocaoCorreta) {
                        // Verifica a proporcao estequiometrica no medidor magico
                        if (fabsf(unidadesBaseDespejada - unidadesBaseAlvo) <= 0.25f) {
                            pocoes[pocaoSelecionada].visivel = false;
                            caldeiraoAtivo = true;
                            liberarBitmapSeguro(&imgCaldeiraoVermelho);

                            // Avanca direto para a parte 3 mantendo a imagem da Ani na tela
                            parteFase1 = 3;
                            grimorioAberto = false;
                            arrastando = false;
                            carregarRecursosJogoBase(&fundoJogo, &imgCaldeiraoVermelho,
                                &imagemAni, pocoes, totalPocoes);
                            reiniciarPocoes(pocoes, totalPocoes);
                        }
                        else {
                            // Quantidade insuficiente ou excessiva
                            vidas--;
                            unidadesBaseDespejada = 0.0f;

                            pocoes[pocaoSelecionada].x =
                                pocoes[pocaoSelecionada].xInicial;
                            pocoes[pocaoSelecionada].y =
                                pocoes[pocaoSelecionada].yInicial;

                            if (vidas <= 0) {
                                popupDerrota = true;
                                grimorioAberto = false;
                                arrastando = false;
                            }
                        }
                    }
                    else {
                        vidas--;
                        unidadesBaseDespejada = 0.0f;

                        pocoes[pocaoSelecionada].x =
                            pocoes[pocaoSelecionada].xInicial;
                        pocoes[pocaoSelecionada].y =
                            pocoes[pocaoSelecionada].yInicial;

                        if (vidas <= 0) {
                            popupDerrota = true;
                            grimorioAberto = false;
                            arrastando = false;
                        }
                    }
                }
            }

            despejandoNoCaldeirao = false;
            arrastando = false;
            pocaoSelecionada = -1;
        }

        // DESENHAR TELAS
        if (redesenhar && al_is_event_queue_empty(fila)) {
            redesenhar = false;

            if (telaAtual == MENU) {
                desenharFundo(fundoMenu, larguraTela, alturaTela);
                desenharBotao(fonte, jogar);
                desenharBotao(fonte, instrucao);
                desenharBotao(fonte, sair);
            }
            else if (telaAtual == INSTRUCAO) {
                desenharFundo(fundoMenu, larguraTela, alturaTela);

                al_draw_filled_rectangle(400, 180, 1520, 800,
                    al_map_rgba(20, 10, 30, 220));
                al_draw_rectangle(400, 180, 1520, 800,
                    al_map_rgb(180, 140, 200), 4);

                al_draw_text(fonte, al_map_rgb(255, 255, 255),
                    960, 230, ALLEGRO_ALIGN_CENTER, "INSTRUCOES DO JOGO");
                al_draw_text(fonte, al_map_rgb(255, 255, 255),
                    470, 320, 0,
                    "1. Consulte o Grimorio para entender acidos, bases e formacao de sais.");
                al_draw_text(fonte, al_map_rgb(255, 255, 255),
                    470, 380, 0,
                    "2. Parte 1: clique na base correta. Parte 2: arraste e meca no caldeirao.");
                al_draw_text(fonte, al_map_rgb(255, 255, 255),
                    470, 440, 0,
                    "3. Parte 3: combine os ions do acido e da base para escolher o sal.");
                al_draw_text(fonte, al_map_rgb(255, 255, 255),
                    470, 500, 0,
                    "4. Erros na escolha ou na proporcao estequiometrica tiram 1 vida.");
                al_draw_text(fonte, al_map_rgb(255, 255, 255),
                    470, 560, 0,
                    "5. Voce tem tres vidas para completar o desafio.");

                Botao voltar = { 50, 850, 250, 920, "VOLTAR" };
                desenharBotao(fonte, voltar);
            }
            else if (telaAtual == JOGO) {
                desenharFundo(fundoJogo, larguraTela, alturaTela);

                // Indicacao da fase atual e etapa
                if (fase == 1) {
                    const char* tituloEtapa = "FASE 1 - PARTE 1";
                    if (parteFase1 == 2) tituloEtapa = "FASE 1 - PARTE 2 (NEUTRALIZACAO)";
                    else if (parteFase1 == 3) tituloEtapa = "FASE 1 - PARTE 3 (IDENTIFICAR O SAL)";

                    al_draw_text(fonte, al_map_rgb(255, 255, 255),
                        960, 20, ALLEGRO_ALIGN_CENTER, tituloEtapa);
                }
                else {
                    al_draw_text(fonte, al_map_rgb(255, 255, 255),
                        960, 20, ALLEGRO_ALIGN_CENTER, "FASE 2");
                }

                // Desenhar o Caldeirao
                ALLEGRO_BITMAP* imgCaldeiraoAtual =
                    caldeiraoAtivo ? imgCaldeiraoAzul : imgCaldeiraoVermelho;

                if (imgCaldeiraoAtual) {
                    al_draw_scaled_bitmap(
                        imgCaldeiraoAtual, 0, 0,
                        al_get_bitmap_width(imgCaldeiraoAtual),
                        al_get_bitmap_height(imgCaldeiraoAtual),
                        ret.x1, ret.y1,
                        ret.x2 - ret.x1, ret.y2 - ret.y1, 0
                    );
                }
                else {
                    al_draw_filled_rectangle(
                        ret.x1, ret.y1, ret.x2, ret.y2,
                        caldeiraoAtivo ? al_map_rgb(0, 0, 255) :
                        al_map_rgb(255, 0, 0)
                    );
                }

                // Exibir o Medidor Magico na regiao marcada ao arrastar na parte 2
                if (fase == 1 && parteFase1 == 2 &&
                    (arrastando || unidadesBaseDespejada > 0.0f || caldeiraoAtivo)) {
                    desenharMedidorMagico(fonte, 1275, 530, 44, 270,
                        unidadesAcido, unidadesBaseDespejada,
                        unidadesBaseAlvo, capacidadeMaxMedidor);
                }

                // Desenhar as Pocoes
                for (int i = 0; i < totalPocoes; i++) {
                    if (pocoes[i].visivel) {
                        if (pocoes[i].imagem) {
                            al_draw_scaled_bitmap(
                                pocoes[i].imagem, 0, 0,
                                al_get_bitmap_width(pocoes[i].imagem),
                                al_get_bitmap_height(pocoes[i].imagem),
                                pocoes[i].x, pocoes[i].y,
                                pocoes[i].largura, pocoes[i].altura, 0
                            );
                        }
                        else {
                            al_draw_filled_rectangle(
                                pocoes[i].x, pocoes[i].y,
                                pocoes[i].x + pocoes[i].largura,
                                pocoes[i].y + pocoes[i].altura,
                                al_map_rgb(120, 80, 180)
                            );
                        }
                    }
                }

                // Sistema de vidas: tres coracoes
                for (int v = 0; v < vidas; v++) {
                    float xCoracao = 30 + (v * 60);
                    float yCoracao = 25;
                    ALLEGRO_COLOR vermelho = al_map_rgb(255, 0, 0);

                    al_draw_filled_circle(xCoracao + 15, yCoracao + 15,
                        13, vermelho);
                    al_draw_filled_circle(xCoracao + 33, yCoracao + 15,
                        13, vermelho);
                    al_draw_filled_triangle(
                        xCoracao + 3, yCoracao + 19,
                        xCoracao + 45, yCoracao + 19,
                        xCoracao + 24, yCoracao + 47,
                        vermelho
                    );
                }

                // Personagem Ani (mantida na tela na parte 1, parte 2 e parte 3)
                if (imagemAni) {
                    al_draw_scaled_bitmap(
                        imagemAni, 0, 0,
                        al_get_bitmap_width(imagemAni),
                        al_get_bitmap_height(imagemAni),
                        20, 680, 220, 270, 0
                    );
                }

                // Balao de texto da Ani na parte 1 (temporizado) ou na parte 3 (dica do sal)
                if (fase == 1 && parteFase1 == 1 && aniFalando) {
                    al_draw_filled_rectangle(250, 750, 720, 830,
                        al_map_rgb(255, 255, 240));
                    al_draw_rectangle(250, 750, 720, 830,
                        al_map_rgb(80, 40, 20), 3);

                    if (etapaFalaAni == 0) {
                        al_draw_text(fonte, al_map_rgb(40, 20, 10),
                            265, 778, 0,
                            "Salve lek, sua missao: neutralizar o acido do caldeirao");
                    }
                    else {
                        al_draw_text(fonte, al_map_rgb(40, 20, 10),
                            265, 778, 0,
                            "Use o grimorio para descobrir a pocao correta \xf0\x9f\xa4\x99");
                    }
                }
                else if (fase == 1 && parteFase1 == 3 && !popupSalConcluido) {
                    al_draw_filled_rectangle(250, 735, 860, 845,
                        al_map_rgb(255, 255, 240));
                    al_draw_rectangle(250, 735, 860, 845,
                        al_map_rgb(80, 40, 20), 3);

                    al_draw_text(fonte, al_map_rgb(40, 20, 10),
                        265, 755, 0,
                        "Voce esta quase conseguindo, aprendiz! Lembre-se de observar");
                    al_draw_text(fonte, al_map_rgb(40, 20, 10),
                        265, 780, 0,
                        "os elementos que vieram do acido e da base. Como eles podem");
                    al_draw_text(fonte, al_map_rgb(40, 20, 10),
                        265, 805, 0,
                        "se combinar para formar um novo composto?");
                }

                desenharBotao(fonte, botaoGrimorio);

                if (grimorioAberto) {
                    desenharGrimorio(fonte);
                }

                // POP-UP DE ACERTO DA POCAO (AVANCO PARA PARTE 2 DA FASE 1)
                if (popupAcertoPocao) {
                    al_draw_filled_rectangle(0, 0, larguraTela, alturaTela,
                        al_map_rgba(0, 0, 0, 190));

                    al_draw_filled_rectangle(420, 300, 1500, 700,
                        al_map_rgb(45, 25, 55));
                    al_draw_rectangle(420, 300, 1500, 700,
                        al_map_rgb(180, 140, 200), 5);

                    al_draw_text(fonte, al_map_rgb(150, 255, 150),
                        960, 390, ALLEGRO_ALIGN_CENTER,
                        "Voce acertou a pocao que neutraliza o acido do caldeirao.");
                    al_draw_text(fonte, al_map_rgb(255, 255, 255),
                        960, 450, ALLEGRO_ALIGN_CENTER,
                        "Agora vamos neutralizar!");

                    desenharBotao(fonte, continuarNeutralizacao);
                }

                // POP-UP DE CONCLUSAO DA PARTE 3 (SAL IDENTIFICADO)
                if (popupSalConcluido) {
                    al_draw_filled_rectangle(0, 0, larguraTela, alturaTela,
                        al_map_rgba(0, 0, 0, 190));

                    al_draw_filled_rectangle(400, 290, 1520, 710,
                        al_map_rgb(45, 25, 55));
                    al_draw_rectangle(400, 290, 1520, 710,
                        al_map_rgb(180, 140, 200), 5);

                    al_draw_text(fonte, al_map_rgb(150, 255, 150),
                        960, 380, ALLEGRO_ALIGN_CENTER,
                        "MANDOU BEM! Voce identificou o sal NaCl formado na reacao!");
                    al_draw_text(fonte, al_map_rgb(255, 255, 255),
                        960, 440, ALLEGRO_ALIGN_CENTER,
                        "Na+ (da base NaOH) + Cl- (do acido HCl) -> NaCl + H2O.");

                    desenharBotao(fonte, concluirFase1);
                }

                // POP-UP DE DERROTA
                if (popupDerrota) {
                    al_draw_filled_rectangle(0, 0, larguraTela, alturaTela,
                        al_map_rgba(0, 0, 0, 190));

                    al_draw_filled_rectangle(500, 300, 1420, 700,
                        al_map_rgb(45, 25, 55));
                    al_draw_rectangle(500, 300, 1420, 700,
                        al_map_rgb(180, 140, 200), 5);

                    al_draw_text(fonte, al_map_rgb(255, 100, 100),
                        960, 400, ALLEGRO_ALIGN_CENTER, "VOCE PERDEU!");
                    al_draw_text(fonte, al_map_rgb(255, 255, 255),
                        960, 470, ALLEGRO_ALIGN_CENTER,
                        "Suas vidas acabaram. Tente novamente!");

                    desenharBotao(fonte, voltarMenu);
                    desenharBotao(fonte, tentarNovamente);
                }
            }

            al_flip_display();
        }
    }

    // LIBERAR MEMORIA FINAL
    liberarRecursosMenu(&fundoMenu);
    liberarRecursosJogo(&fundoJogo, &imgCaldeiraoVermelho, &imgCaldeiraoAzul,
        &imagemAni, pocoes, totalPocoes);

    al_destroy_font(fonte);
    al_destroy_timer(timer);
    al_destroy_event_queue(fila);
    al_destroy_display(display);

    return 0;
}