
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

#define POCAO_BASE_FASE1 1
#define POCAO_SAL_FASE1 3

#define POCAO_BASE_FASE2 4
#define POCAO_SAL_FASE2 5

#define RAZAO_BASE_FASE1 2.0f
#define RAZAO_BASE_FASE2 2.0f

#define CAPACIDADE_MAX_MEDIDOR 6.0f
#define VELOCIDADE_DESPEJO (1.6f / 60.0f)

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
    MENU, SELECAO_FASE, JOGO, INSTRUCAO
} Tela;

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

void desenharBotao(ALLEGRO_FONT* fonte, Botao b) {
    al_draw_filled_rectangle(
        b.x1, b.y1, b.x2, b.y2,
        al_map_rgb(65, 35, 80)
    );

    al_draw_rectangle(
        b.x1, b.y1, b.x2, b.y2,
        al_map_rgb(180, 140, 200), 3
    );

    al_draw_text(
        fonte,
        al_map_rgb(255, 255, 255),
        (b.x1 + b.x2) / 2,
        (b.y1 + b.y2) / 2 - 12,
        ALLEGRO_ALIGN_CENTER,
        b.texto
    );
}

void desenharIconeFase(ALLEGRO_FONT* fonte, Botao b, ALLEGRO_COLOR corDestaque) {
    al_draw_filled_rectangle(
        b.x1, b.y1, b.x2, b.y2,
        al_map_rgba(45, 22, 62, 235)
    );

    al_draw_rectangle(
        b.x1, b.y1, b.x2, b.y2,
        corDestaque, 4
    );

    float cx = (b.x1 + b.x2) / 2.0f;
    float cy = b.y1 + 88.0f;

    al_draw_filled_circle(cx, cy, 44.0f, corDestaque);
    al_draw_circle(cx, cy, 50.0f, al_map_rgb(240, 220, 255), 2.0f);

    float yTexto = b.y1 + 178.0f;

    al_draw_text(
        fonte,
        al_map_rgb(255, 255, 255),
        cx, yTexto,
        ALLEGRO_ALIGN_CENTER,
        b.texto
    );
}

bool clicouBotao(Botao b, float x, float y) {
    return x >= b.x1 && x <= b.x2 &&
        y >= b.y1 && y <= b.y2;
}

void desenharFundo(ALLEGRO_BITMAP* img) {
    if (img) {
        al_draw_scaled_bitmap(
            img,
            0, 0,
            al_get_bitmap_width(img),
            al_get_bitmap_height(img),
            0, 0,
            LARGURA_TELA,
            ALTURA_TELA,
            0
        );
    }
    else {
        al_clear_to_color(al_map_rgb(20, 15, 25));
    }
}

void reiniciarPocoes(Pocao pocoes[]) {
    for (int i = 0; i < TOTAL_POCOES; i++) {
        pocoes[i].x = pocoes[i].xInicial;
        pocoes[i].y = pocoes[i].yInicial;
        pocoes[i].visivel = true;
    }
}

void desenharMedidorMagico(
    ALLEGRO_FONT* fonte,
    float x,
    float y,
    float largura,
    float altura,
    float unidadesAcido,
    float unidadesBaseAtual,
    float unidadesBaseAlvo,
    int fase
) {
    float painelX1 = x - 35.0f;
    float painelY1 = y - 65.0f;
    float painelX2 = x + largura + 95.0f;
    float painelY2 = y + altura + 52.0f;

    float centroPainelX = (painelX1 + painelX2) / 2.0f;

    al_draw_filled_rectangle(
        painelX1, painelY1, painelX2, painelY2,
        al_map_rgba(25, 15, 38, 225)
    );

    al_draw_rectangle(
        painelX1, painelY1, painelX2, painelY2,
        al_map_rgb(180, 140, 200), 3
    );

    al_draw_text(
        fonte,
        al_map_rgb(230, 200, 255),
        centroPainelX,
        y - 48,
        ALLEGRO_ALIGN_CENTER,
        "MEDIDOR MAGICO"
    );

    char texto[64];

    snprintf(
        texto, sizeof(texto),
        fase == 1 ? "Acido HCl: %.0f un." : "Acido H2SO4: %.0f un.",
        unidadesAcido
    );

    al_draw_text(
        fonte,
        al_map_rgb(255, 130, 130),
        centroPainelX,
        y - 28,
        ALLEGRO_ALIGN_CENTER,
        texto
    );

    al_draw_filled_rectangle(
        x, y,
        x + largura, y + altura,
        al_map_rgb(35, 25, 45)
    );

    float proporcao = unidadesBaseAtual / CAPACIDADE_MAX_MEDIDOR;

    if (proporcao > 1.0f) proporcao = 1.0f;
    if (proporcao < 0.0f) proporcao = 0.0f;

    float alturaPreenchida = altura * proporcao;

    float diferenca = fabsf(unidadesBaseAtual - unidadesBaseAlvo);

    ALLEGRO_COLOR corLiquido =
        (unidadesBaseAtual < unidadesBaseAlvo - 0.25f)
        ? al_map_rgb(240, 180, 50)
        : (diferenca <= 0.25f
            ? al_map_rgb(70, 220, 130)
            : al_map_rgb(235, 75, 75));

    if (alturaPreenchida > 0) {
        al_draw_filled_rectangle(
            x + 2,
            y + altura - alturaPreenchida,
            x + largura - 2,
            y + altura - 2,
            corLiquido
        );
    }

    al_draw_rectangle(
        x, y,
        x + largura, y + altura,
        al_map_rgb(210, 185, 230), 3
    );

    for (int u = 1; u <= (int)CAPACIDADE_MAX_MEDIDOR; u++) {
        float yMarca = y + altura -
            (altura * ((float)u / CAPACIDADE_MAX_MEDIDOR));

        al_draw_line(
            x - 8, yMarca,
            x + largura + 8, yMarca,
            al_map_rgb(200, 200, 200), 1
        );

        snprintf(texto, sizeof(texto), "%d un", u);

        al_draw_text(
            fonte,
            al_map_rgb(220, 220, 220),
            x + largura + 14,
            yMarca - 4,
            0,
            texto
        );
    }

    float yAlvo = y + altura -
        (altura * (unidadesBaseAlvo / CAPACIDADE_MAX_MEDIDOR));

    al_draw_line(
        x - 12, yAlvo,
        x + largura + 12, yAlvo,
        al_map_rgb(100, 255, 160), 3
    );

    snprintf(
        texto, sizeof(texto),
        fase == 1 ? "NaOH: %.1f / %.0f" : "KOH: %.1f / %.0f",
        unidadesBaseAtual,
        unidadesBaseAlvo
    );

    al_draw_text(
        fonte,
        al_map_rgb(255, 255, 255),
        centroPainelX,
        y + altura + 18,
        ALLEGRO_ALIGN_CENTER,
        texto
    );
}

static void desenharGrimorioFase1Antigo(ALLEGRO_FONT* fonte) {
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

void desenharGrimorio(ALLEGRO_FONT* fonte, int fase, int parteFase1) {
    /* A Fase 1 utiliza o grimorio original, sem alterar seu visual. */
    if (fase == 1) {
        desenharGrimorioFase1Antigo(fonte);
        return;
    }

    ALLEGRO_COLOR corTexto = al_map_rgb(65, 35, 20);
    ALLEGRO_COLOR corLinha = al_map_rgb(145, 112, 75);
    ALLEGRO_COLOR corTitulo = al_map_rgb(80, 42, 25);

    al_draw_filled_rectangle(
        0, 0,
        LARGURA_TELA, ALTURA_TELA,
        al_map_rgba(0, 0, 0, 180)
    );

    al_draw_filled_rectangle(
        460, 150, 1460, 850,
        al_map_rgb(218, 190, 135)
    );

    al_draw_rectangle(
        460, 150, 1460, 850,
        al_map_rgb(75, 40, 20), 8
    );

    al_draw_line(
        960, 165, 960, 835,
        al_map_rgb(110, 75, 40), 4
    );

    al_draw_filled_rectangle(
        1390, 160, 1430, 200,
        al_map_rgb(130, 35, 35)
    );

    al_draw_text(
        fonte,
        al_map_rgb(255, 255, 255),
        1410, 168,
        ALLEGRO_ALIGN_CENTER,
        "X"
    );

    /* GRIMORIO DA FASE 2 - DICAS SEM ENTREGAR AS RESPOSTAS */

    if (fase == 2) {
        al_draw_text(fonte, corTitulo, 710, 205,
            ALLEGRO_ALIGN_CENTER, "CONHECENDO AS SUBSTANCIAS");
        al_draw_text(fonte, corTitulo, 1210, 205,
            ALLEGRO_ALIGN_CENTER, "ENTENDENDO A REACAO");

        al_draw_text(fonte, corTitulo, 485, 250, 0,
            "1. OBSERVE O ACIDO DO CALDEIRAO");
        al_draw_text(fonte, corTexto, 485, 280, 0,
            "O acido sulfurico (H2SO4) pode liberar");
        al_draw_text(fonte, corTexto, 485, 305, 0,
            "dois ions H+ por molecula.");
        al_draw_text(fonte, corTexto, 485, 330, 0,
            "Esses ions participam da neutralizacao.");

        al_draw_line(480, 365, 940, 365, corLinha, 1);
        al_draw_text(fonte, corTitulo, 485, 390, 0,
            "2. INVESTIGUE AS BASES");
        al_draw_text(fonte, corTexto, 485, 420, 0,
            "Bases possuem o ion hidroxila (OH-).");
        al_draw_text(fonte, corTexto, 485, 450, 0,
            "Cada unidade de uma base fornece");
        al_draw_text(fonte, corTexto, 485, 475, 0,
            "um ion OH- para reagir com H+.");
        al_draw_text(fonte, corTexto, 485, 515, 0,
            "Compare a quantidade de H+ do acido");
        al_draw_text(fonte, corTexto, 485, 540, 0,
            "com a quantidade de OH- fornecida.");

        al_draw_line(480, 580, 940, 580, corLinha, 1);
        al_draw_text(fonte, corTitulo, 485, 605, 0,
            "3. UMA DICA IMPORTANTE");
        al_draw_text(fonte, corTexto, 485, 635, 0,
            "A neutralizacao acontece quando os ions");
        al_draw_text(fonte, corTexto, 485, 660, 0,
            "H+ e OH- reagem na proporcao correta.");
        al_draw_text(fonte, corTexto, 485, 705, 0,
            "Use o medidor para descobrir a quantidade");
        al_draw_text(fonte, corTexto, 485, 730, 0,
            "necessaria, sem ultrapassar o limite.");

        al_draw_text(fonte, corTitulo, 990, 250, 0,
            "4. COMO ACONTECE A NEUTRALIZACAO?");
        al_draw_text(fonte, corTexto, 990, 280, 0,
            "O ion H+ do acido reage com o ion OH-");
        al_draw_text(fonte, corTexto, 990, 305, 0,
            "da base, formando agua (H2O).");

        al_draw_filled_rectangle(1000, 345, 1425, 395,
            al_map_rgb(202, 172, 115));
        al_draw_rectangle(1000, 345, 1425, 395, corLinha, 2);
        al_draw_text(fonte, corTitulo, 1212, 362,
            ALLEGRO_ALIGN_CENTER, "H+  +  OH-  ->  H2O");

        al_draw_line(985, 420, 1440, 420, corLinha, 1);
        al_draw_text(fonte, corTitulo, 990, 445, 0,
            "5. COMO DESCOBRIR O SAL?");
        al_draw_text(fonte, corTexto, 990, 475, 0,
            "Depois da formacao da agua, outros ions");
        al_draw_text(fonte, corTexto, 990, 500, 0,
            "permanecem e podem formar o sal.");
        al_draw_text(fonte, corTexto, 990, 535, 0,
            "Observe o ion sulfato (SO4 2-), que possui");
        al_draw_text(fonte, corTexto, 990, 560, 0,
            "carga negativa igual a -2.");
        al_draw_text(fonte, corTexto, 990, 595, 0,
            "O outro ion precisa ter carga positiva.");
        al_draw_text(fonte, corTexto, 990, 625, 0,
            "A formula do sal deve ficar eletricamente");
        al_draw_text(fonte, corTexto, 990, 650, 0,
            "neutra, equilibrando as cargas.");

        al_draw_line(985, 680, 1440, 680, corLinha, 1);
        al_draw_filled_rectangle(990, 700, 1435, 805,
            al_map_rgb(202, 172, 115));
        al_draw_rectangle(990, 700, 1435, 805, corLinha, 2);
        al_draw_text(fonte, corTitulo, 1212, 712,
            ALLEGRO_ALIGN_CENTER, "DESAFIO DA APRENDIZ");
        al_draw_text(fonte, corTexto, 1005, 742, 0,
            "Quantos ions positivos sao necessarios");
        al_draw_text(fonte, corTexto, 1005, 767, 0,
            "para equilibrar a carga -2 do sulfato?");
        return;
    }

    /* GRIMORIO DA FASE 1 - NEUTRALIZACAO */

    if (fase == 1 && parteFase1 == 2) {
        al_draw_text(fonte, corTitulo, 710, 205,
            ALLEGRO_ALIGN_CENTER, "ANOTACOES DA BRUXA");

        al_draw_text(fonte, corTitulo, 1210, 205,
            ALLEGRO_ALIGN_CENTER, "ANOTACOES DA BRUXA");

        al_draw_text(fonte, corTitulo, 485, 250, 0,
            "1. A REACAO DE NEUTRALIZACAO");

        al_draw_text(fonte, corTexto, 485, 276, 0,
            "Acido + Base -> Sal + Agua");

        al_draw_text(fonte, corTexto, 485, 302, 0,
            "O acido sulfurico (HCl) reage com o");

        al_draw_text(fonte, corTexto, 485, 324, 0,
            "hidroxido de sodio (NaOH), formando um sal");

        al_draw_line(480, 352, 940, 352, corLinha, 1);

        al_draw_text(fonte, corTitulo, 485, 372, 0,
            "2. A PROPORCAO CORRETA");

        al_draw_filled_rectangle(
            490, 396, 930, 442,
            al_map_rgb(202, 172, 115)
        );

        al_draw_rectangle(
            490, 396, 930, 442,
            corLinha, 2
        );

        al_draw_text(
            fonte, corTitulo, 710, 411,
            ALLEGRO_ALIGN_CENTER,
            "HCl + NaOH"
        );

        al_draw_text(fonte, corTexto, 485, 462, 0,
            "Para cada 1 mol de acido sulfurico,");

        al_draw_text(fonte, corTexto, 485, 484, 0,
            "e necessario 1 mol de hidroxido de sodio.");

        al_draw_line(480, 514, 940, 514, corLinha, 1);

        al_draw_text(fonte, corTitulo, 485, 534, 0,
            "3. POR QUE E NECESSARIO APENAS 1 MOL?");

        al_draw_text(fonte, corTexto, 485, 562, 0,
            "O HCl possui hidrogenios ionizaveis (H+).");

        al_draw_text(fonte, corTexto, 485, 586, 0,
            "Cada NaOH fornece um ion hidroxido (OH-).");

        al_draw_text(fonte, corTexto, 485, 610, 0,
            "Assim, H+ reage com OH-, formando");

        al_draw_text(fonte, corTexto, 485, 634, 0,
            "moleculas de agua.");

        al_draw_text(fonte, corTitulo, 990, 250, 0,
            "LEMBRETE DA BRUXA");

        al_draw_line(985, 272, 1440, 272, corLinha, 1);

        al_draw_text(fonte, corTexto, 990, 296, 0,
            "- Acidos: aumentam H+ em solucao.");

        al_draw_text(fonte, corTexto, 990, 324, 0,
            "- Bases: aumentam OH- em solucao.");

        al_draw_text(fonte, corTexto, 990, 352, 0,
            "- Neutralizacao: forma sal e agua.");

        al_draw_text(fonte, corTexto, 990, 380, 0,
            "- A proporcao desta reacao e 1:1.");

        al_draw_line(985, 430, 1440, 430, corLinha, 1);

        al_draw_filled_rectangle(
            990, 455, 1435, 610,
            al_map_rgb(202, 172, 115)
        );

        al_draw_rectangle(
            990, 455, 1435, 610,
            corLinha, 2
        );

        al_draw_text(
            fonte, corTitulo, 1212, 477,
            ALLEGRO_ALIGN_CENTER,
            "SEGREDO DA BRUXA"
        );

        al_draw_text(fonte, corTexto, 1005, 515, 0,
            "Nao basta escolher os ingredientes certos!");

        al_draw_text(fonte, corTexto, 1005, 543, 0,
            "E preciso utilizar a quantidade correta de cada");

        al_draw_text(fonte, corTexto, 1005, 571, 0,
            "reagente para completar a neutralizacao.");

        return;
    }

    /* GRIMORIO DA FASE 1 - IDENTIFICACAO DO SAL */

    if (fase == 1 && parteFase1 == 3) {
        al_draw_text(fonte, corTitulo, 710, 200,
            ALLEGRO_ALIGN_CENTER, "ANOTACOES DA BRUXA");

        al_draw_text(fonte, corTitulo, 1210, 200,
            ALLEGRO_ALIGN_CENTER, "ANOTACOES DA BRUXA");

        al_draw_text(fonte, corTitulo, 485, 238, 0,
            "1. COMO IDENTIFICAR O SAL FORMADO?");

        al_draw_text(fonte, corTexto, 485, 260, 0,
            "Durante uma reacao de neutralizacao, o acido e");

        al_draw_text(fonte, corTexto, 485, 278, 0,
            "a base fornecem ions que combinam para sal e agua.");

        al_draw_text(fonte, corTexto, 485, 298, 0,
            "Entre acido cloridrico (HCl) e NaOH, temos:");

        al_draw_text(fonte, corTexto, 485, 318, 0,
            "- HCl: fornece os ions H+ e Cl-.");

        al_draw_text(fonte, corTexto, 485, 338, 0,
            "- NaOH: fornece os ions Na+ e OH-.");

        al_draw_line(480, 362, 940, 362, corLinha, 1);

        al_draw_text(fonte, corTitulo, 485, 378, 0,
            "2. COMO O SAL E FORMADO?");

        al_draw_text(fonte, corTexto, 485, 400, 0,
            "Durante a reacao:");

        al_draw_text(fonte, corTexto, 485, 420, 0,
            "- H+ combina-se com OH-, formando agua (H2O).");

        al_draw_text(fonte, corTexto, 485, 440, 0,
            "- Na+ combina-se com Cl-, formando o sal.");

        al_draw_line(480, 464, 940, 464, corLinha, 1);

        al_draw_text(fonte, corTitulo, 485, 480, 0,
            "3. COMO DESCOBRIR A FORMULA DO SAL?");

        al_draw_text(fonte, corTexto, 485, 502, 0,
            "Para montar a formula, observe as cargas:");

        al_draw_text(fonte, corTexto, 485, 522, 0,
            "- Sodio (Na+): possui carga positiva +1.");

        al_draw_text(fonte, corTexto, 485, 542, 0,
            "- Cloreto (Cl-): possui carga negativa -1.");

        al_draw_text(fonte, corTexto, 485, 566, 0,
            "As cargas se equilibram na proporcao de 1:1,");

        al_draw_text(fonte, corTexto, 485, 586, 0,
            "formando um composto eletricamente neutro.");

        al_draw_text(fonte, corTitulo, 990, 238, 0,
            "LEMBRETE DA BRUXA");

        al_draw_text(fonte, corTexto, 990, 260, 0,
            "- O cation e o ion com carga positiva.");

        al_draw_text(fonte, corTexto, 990, 280, 0,
            "- O anion e o ion com carga negativa.");

        al_draw_text(fonte, corTexto, 990, 300, 0,
            "- A combinacao deve ser eletricamente neutra.");

        al_draw_text(fonte, corTexto, 990, 320, 0,
            "- O sal vem dos ions que nao formaram agua.");

        al_draw_line(985, 348, 1440, 348, corLinha, 1);

        al_draw_filled_rectangle(
            990, 364, 1435, 476,
            al_map_rgb(202, 172, 115)
        );

        al_draw_rectangle(
            990, 364, 1435, 476,
            corLinha, 2
        );

        al_draw_text(
            fonte, corTitulo, 1212, 380,
            ALLEGRO_ALIGN_CENTER,
            "SEGREDO DA BRUXA"
        );

        al_draw_text(fonte, corTexto, 1002, 406, 0,
            "Nem todo sal possui a mesma composicao!");

        al_draw_text(fonte, corTexto, 1002, 428, 0,
            "Observe os ions restantes apos formar a agua");

        al_draw_text(fonte, corTexto, 1002, 450, 0,
            "para descobrir qual sal foi produzido.");

        al_draw_line(985, 496, 1440, 496, corLinha, 1);

        al_draw_filled_rectangle(
            990, 512, 1435, 624,
            al_map_rgb(202, 172, 115)
        );

        al_draw_rectangle(
            990, 512, 1435, 624,
            corLinha, 2
        );

        al_draw_text(
            fonte, corTitulo, 1212, 528,
            ALLEGRO_ALIGN_CENTER,
            "DESAFIO DA APRENDIZ"
        );

        al_draw_text(fonte, corTexto, 1002, 556, 0,
            "O acido cloridrico reagiu com o hidroxido");

        al_draw_text(fonte, corTexto, 1002, 578, 0,
            "de sodio. Qual sal foi formado nessa");

        al_draw_text(fonte, corTexto, 1002, 600, 0,
            "neutralizacao?");

        return;
    }

    /* GRIMORIO PRINCIPAL */

    al_draw_text(
        fonte, corTitulo, 710, 205,
        ALLEGRO_ALIGN_CENTER,
        "GRIMORIO DE QUIMICA"
    );

    al_draw_text(
        fonte, corTitulo, 1210, 205,
        ALLEGRO_ALIGN_CENTER,
        "ANOTACOES DA BRUXA"
    );

    al_draw_text(fonte, corTexto, 485, 245, 0,
        "TABELA COMPARATIVA DOS COMPOSTOS");

    al_draw_text(fonte, corTexto, 485, 275, 0, "Composto");
    al_draw_text(fonte, corTexto, 575, 275, 0, "pH");
    al_draw_text(fonte, corTexto, 635, 275, 0, "OH-?");
    al_draw_text(fonte, corTexto, 730, 275, 0, "Conduz?");

    al_draw_line(480, 292, 940, 292, corLinha, 1);

    const char* compostos[5][4] = {
        { "H2SO4", "0 a 2", "Nao", "Sim, em agua" },
        { "NaOH", "13 a 14", "Sim", "Sim, em agua" },
        { "KOH", "13 a 14", "Sim", "Sim, em agua" },
        { "NaCl", "7", "Nao", "Dissolvido/fundido" },
        { "CO2", "5,6*", "Nao", "Nao, puro" }
    };

    for (int i = 0; i < 5; i++) {
        float y = 305.0f + i * 33.0f;

        al_draw_text(fonte, corTexto, 485, y, 0, compostos[i][0]);
        al_draw_text(fonte, corTexto, 575, y, 0, compostos[i][1]);
        al_draw_text(fonte, corTexto, 635, y, 0, compostos[i][2]);
        al_draw_text(fonte, corTexto, 730, y, 0, compostos[i][3]);

        al_draw_line(480, y + 20, 940, y + 20, corLinha, 1);
    }

    al_draw_text(fonte, corTexto, 485, 535, 0,
        "RESUMO DAS FAMILIAS DA TABELA PERIODICA");

    al_draw_text(fonte, corTexto, 485, 565, 0, "Elemento");
    al_draw_text(fonte, corTexto, 585, 565, 0, "Simbolo");
    al_draw_text(fonte, corTexto, 675, 565, 0, "Classificacao");
    al_draw_text(fonte, corTexto, 865, 565, 0, "Grupo");

    al_draw_line(480, 582, 940, 582, corLinha, 1);

    const char* elementos[7][4] = {
        { "Hidrogenio", "H", "Nao metal", "1" },
        { "Sodio", "Na", "Metal alcalino", "1" },
        { "Potassio", "K", "Metal alcalino", "1" },
        { "Carbono", "C", "Ametal", "14" },
        { "Oxigenio", "O", "Ametal", "16" },
        { "Enxofre", "S", "Ametal", "16" },
        { "Cloro", "Cl", "Ametal", "17" }
    };

    for (int i = 0; i < 7; i++) {
        float y = 592.0f + i * 30.0f;

        al_draw_text(fonte, corTexto, 485, y, 0, elementos[i][0]);
        al_draw_text(fonte, corTexto, 585, y, 0, elementos[i][1]);
        al_draw_text(fonte, corTexto, 675, y, 0, elementos[i][2]);
        al_draw_text(fonte, corTexto, 865, y, 0, elementos[i][3]);

        if (i < 6) {
            al_draw_line(480, y + 20, 940, y + 20, corLinha, 1);
        }
    }

    al_draw_text(
        fonte, corTitulo, 1210, 245,
        ALLEGRO_ALIGN_CENTER,
        "CARACTERISTICAS DAS BASES E SAIS"
    );

    al_draw_text(fonte, corTexto, 990, 285, 0,
        "1. PRESENCA DE HIDROXILA");

    al_draw_text(fonte, corTexto, 990, 310, 0,
        "Bases como NaOH e KOH possuem OH- ligado");

    al_draw_text(fonte, corTexto, 990, 330, 0,
        "a cation metalico (Na+, K+); pH > 7.");

    al_draw_text(fonte, corTexto, 990, 370, 0,
        "2. COMO OS SAIS SAO FORMADOS");

    al_draw_text(fonte, corTexto, 990, 395, 0,
        "Acido + Base -> Sal + Agua");

    al_draw_text(fonte, corTexto, 990, 415, 0,
        "O cation da base (ex: Na+, K+) une-se ao");

    al_draw_text(fonte, corTexto, 990, 435, 0,
        "anion do acido (ex: Cl-, SO4 2-), formando");

    al_draw_text(fonte, corTexto, 990, 495, 0,
        "3. CONDUTIVIDADE E IONIZACAO");

    al_draw_text(fonte, corTexto, 990, 520, 0,
        "Sais e bases fortes liberam ions em agua");

    al_draw_text(fonte, corTexto, 990, 540, 0,
        "e conduzem corrente eletrica.");

    al_draw_line(985, 620, 1440, 620, corLinha, 1);

    al_draw_text(fonte, corTitulo, 990, 642, 0,
        "LEMBRETE DA BRUXA");

    al_draw_text(fonte, corTexto, 990, 672, 0,
        "Acidos: aumentam H+ em solucao (pH < 7).");

    al_draw_text(fonte, corTexto, 990, 698, 0,
        "Bases: aumentam OH- em solucao (pH > 7).");
}

static void carregarRecursosJogoBase(
    ALLEGRO_BITMAP** fundoJogo,
    ALLEGRO_BITMAP** imgCaldeiraoVermelho,
    ALLEGRO_BITMAP** imagemAni,
    Pocao pocoes[]
) {
    if (!*fundoJogo) {
        *fundoJogo = carregarBitmapSeguro("fundo.png");
    }

    if (!*imgCaldeiraoVermelho) {
        *imgCaldeiraoVermelho = carregarBitmapSeguro("caldeirao_vermelho.png");
    }

    if (!*imagemAni) {
        *imagemAni = carregarBitmapSeguro("ani.png");
    }

    if (!pocoes[0].imagem) {
        pocoes[0].imagem = carregarBitmapSeguro("pocao_H2SO4.png");
    }

    if (!pocoes[1].imagem) {
        pocoes[1].imagem = carregarBitmapSeguro("pocao_NaOH.png");
    }

    if (!pocoes[2].imagem) {
        pocoes[2].imagem = carregarBitmapSeguro("pocao_CO2.png");
    }

    if (!pocoes[3].imagem) {
        pocoes[3].imagem = carregarBitmapSeguro("pocao_NaCl.png");
    }

    if (!pocoes[4].imagem) {
        pocoes[4].imagem = carregarBitmapSeguro("pocao_KOH.png");
    }

    if (!pocoes[5].imagem) {
        pocoes[5].imagem = carregarBitmapSeguro("pocao_K2SO4.png");
    }
}

static void liberarRecursosJogo(
    ALLEGRO_BITMAP** fundoJogo,
    ALLEGRO_BITMAP** imgCaldeiraoVermelho,
    ALLEGRO_BITMAP** imgCaldeiraoAzul,
    ALLEGRO_BITMAP** imagemAni,
    Pocao pocoes[]
) {
    liberarBitmapSeguro(fundoJogo);
    liberarBitmapSeguro(imgCaldeiraoVermelho);
    liberarBitmapSeguro(imgCaldeiraoAzul);
    liberarBitmapSeguro(imagemAni);

    for (int i = 0; i < TOTAL_POCOES; i++) {
        liberarBitmapSeguro(&pocoes[i].imagem);
    }
}

static void resetarEstadoPartida(
    int faseEscolhida,
    int* vidas,
    int* fase,
    int* parteFase1,
    bool* popupDerrota,
    bool* popupAcertoPocao,
    bool* popupSalConcluido,
    bool* caldeiraoAtivo,
    bool* grimorioAberto,
    bool* arrastando,
    int* pocaoSelecionada,
    float* unidadesBaseDespejada,
    double* tempoInicioFala,
    bool* aniFalando,
    Pocao pocoes[]
) {
    *vidas = 3;
    *fase = faseEscolhida;
    *parteFase1 = 1;

    *popupDerrota = false;
    *popupAcertoPocao = false;
    *popupSalConcluido = false;

    *caldeiraoAtivo = false;
    *grimorioAberto = false;
    *arrastando = false;

    *pocaoSelecionada = -1;
    *unidadesBaseDespejada = 0.0f;

    *tempoInicioFala = al_get_time();
    *aniFalando = true;

    reiniciarPocoes(pocoes);
}

static void iniciarFase(
    int faseEscolhida,
    Tela* telaAtual,
    ALLEGRO_BITMAP** fundoMenu,
    ALLEGRO_BITMAP** fundoJogo,
    ALLEGRO_BITMAP** imgCaldeiraoVermelho,
    ALLEGRO_BITMAP** imgCaldeiraoAzul,
    ALLEGRO_BITMAP** imagemAni,
    Pocao pocoes[],
    int* vidas,
    int* fase,
    int* parteFase1,
    bool* popupDerrota,
    bool* popupAcertoPocao,
    bool* popupSalConcluido,
    bool* caldeiraoAtivo,
    bool* grimorioAberto,
    bool* arrastando,
    int* pocaoSelecionada,
    float* unidadesBaseDespejada,
    double* tempoInicioFala,
    bool* aniFalando
) {
    liberarBitmapSeguro(fundoMenu);

    carregarRecursosJogoBase(
        fundoJogo,
        imgCaldeiraoVermelho,
        imagemAni,
        pocoes
    );

    liberarBitmapSeguro(imgCaldeiraoAzul);

    *telaAtual = JOGO;

    resetarEstadoPartida(
        faseEscolhida,
        vidas,
        fase,
        parteFase1,
        popupDerrota,
        popupAcertoPocao,
        popupSalConcluido,
        caldeiraoAtivo,
        grimorioAberto,
        arrastando,
        pocaoSelecionada,
        unidadesBaseDespejada,
        tempoInicioFala,
        aniFalando,
        pocoes
    );
}

int main() {
    setlocale(LC_ALL, "");

    if (!al_init() || !al_install_mouse()) {
        printf("Erro ao inicializar Allegro ou mouse.\n");
        return 1;
    }

    al_init_primitives_addon();
    al_init_image_addon();
    al_init_font_addon();

    ALLEGRO_DISPLAY* display =
        al_create_display(LARGURA_TELA, ALTURA_TELA);

    if (!display) {
        printf("Erro ao criar a janela.\n");
        return 1;
    }

    ALLEGRO_BITMAP* fundoMenu =
        carregarBitmapSeguro("menu.png");

    ALLEGRO_BITMAP* fundoJogo = NULL;
    ALLEGRO_BITMAP* imgCaldeiraoVermelho = NULL;
    ALLEGRO_BITMAP* imgCaldeiraoAzul = NULL;
    ALLEGRO_BITMAP* imagemAni = NULL;
    ALLEGRO_BITMAP* imagemPocaoLiOH = carregarBitmapSeguro("pocao_LiOH.png");

    ALLEGRO_FONT* fonte = al_create_builtin_font();

    ALLEGRO_TIMER* timer =
        al_create_timer(1.0 / 60.0);

    ALLEGRO_EVENT_QUEUE* fila =
        al_create_event_queue();

    if (!fonte || !timer || !fila) {
        printf("Erro ao criar recursos do jogo.\n");

        liberarBitmapSeguro(&fundoMenu);

        if (fonte) al_destroy_font(fonte);
        if (timer) al_destroy_timer(timer);
        if (fila) al_destroy_event_queue(fila);

        al_destroy_display(display);
        return 1;
    }

    al_register_event_source(
        fila,
        al_get_display_event_source(display)
    );

    al_register_event_source(
        fila,
        al_get_mouse_event_source()
    );

    al_register_event_source(
        fila,
        al_get_timer_event_source(timer)
    );

    Botao jogar = {
        760, 400, 1160, 480, "JOGAR"
    };

    Botao instrucao = {
        760, 510, 1160, 590, "INSTRUCOES"
    };

    Botao sair = {
        760, 620, 1160, 700, "SAIR"
    };

    Botao iconeFase1 = {
        540, 360, 900, 620, "FASE 1"
    };

    Botao iconeFase2 = {
        1020, 360, 1380, 620, "FASE 2"
    };

    Botao voltarSelecao = {
        820, 690, 1100, 765, "VOLTAR"
    };

    Botao botaoGrimorio = {
        1650, 850, 1850, 950, "GRIMORIO"
    };

    Botao voltarMenu = {
        650, 570, 920, 650, "VOLTAR AO MENU"
    };

    Botao tentarNovamente = {
        1000, 570, 1270, 650, "TENTAR NOVAMENTE"
    };

    Botao continuarNeutralizacao = {
        825, 570, 1095, 650, "CONTINUAR"
    };

    Botao concluirFase = {
        800, 570, 1120, 650, "CONCLUIR FASE"
    };

    Tela telaAtual = MENU;

    bool popupDerrota = false;
    bool popupAcertoPocao = false;
    bool popupSalConcluido = false;

    int fase = 1;
    int parteFase1 = 1;

    Retangulo ret = {
        450, 450, 1450, 980
    };

    bool caldeiraoAtivo = false;

    Pocao pocoes[TOTAL_POCOES] = {
        { 220, 20, 220, 20, 120, 150, NULL, true },
        { 90, 195, 90, 195, 120, 150, NULL, true },
        { 1530, 25, 1530, 25, 120, 150, NULL, true },
        { 1680, 195, 1680, 195, 120, 150, NULL, true },
        { 340, 350, 340, 350, 120, 150, NULL, true },
        { 1530, 370, 1530, 370, 120, 150, NULL, true }
    };

    int vidas = 3;

    bool grimorioAberto = false;
    bool arrastando = false;

    int pocaoSelecionada = -1;

    float offsetX = 0;
    float offsetY = 0;

    float unidadesAcido = 2.0f;
    float unidadesBaseDespejada = 0.0f;

    double tempoInicioFala = 0;

    bool aniFalando = true;

    bool estaRodando = true;
    bool redesenhar = true;

    al_start_timer(timer);

    while (estaRodando) {
        ALLEGRO_EVENT evento;

        al_wait_for_event(fila, &evento);

        float razaoBase = (fase == 1)
            ? RAZAO_BASE_FASE1
            : RAZAO_BASE_FASE2;

        float unidadesBaseAlvo =
            unidadesAcido * razaoBase;

        int pocaoBaseCorreta = (fase == 1)
            ? POCAO_BASE_FASE1
            : POCAO_BASE_FASE2;

        int pocaoSalCorreto = (fase == 1)
            ? POCAO_SAL_FASE1
            : POCAO_SAL_FASE2;

        if (evento.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            estaRodando = false;
        }

        else if (evento.type == ALLEGRO_EVENT_TIMER) {
            redesenhar = true;

            if (telaAtual == JOGO &&
                parteFase1 == 1 &&
                aniFalando &&
                (al_get_time() - tempoInicioFala) >= 15.0) {

                aniFalando = false;
            }

            /* DESPEJO DA BASE NAS DUAS FASES */

            if (telaAtual == JOGO &&
                parteFase1 == 2 &&
                !grimorioAberto &&
                !popupDerrota &&
                !popupAcertoPocao &&
                !popupSalConcluido &&
                arrastando &&
                pocaoSelecionada == pocaoBaseCorreta) {

                float cx =
                    pocoes[pocaoSelecionada].x +
                    pocoes[pocaoSelecionada].largura / 2;

                float cy =
                    pocoes[pocaoSelecionada].y +
                    pocoes[pocaoSelecionada].altura / 2;

                if (cx >= ret.x1 && cx <= ret.x2 &&
                    cy >= ret.y1 && cy <= ret.y2) {

                    unidadesBaseDespejada +=
                        VELOCIDADE_DESPEJO;

                    if (unidadesBaseDespejada >
                        CAPACIDADE_MAX_MEDIDOR) {

                        unidadesBaseDespejada =
                            CAPACIDADE_MAX_MEDIDOR;
                    }
                }
            }
        }

        /* CLIQUE DO MOUSE */

        if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN &&
            evento.mouse.button == 1) {

            float mouseX = evento.mouse.x;
            float mouseY = evento.mouse.y;

            if (telaAtual == MENU) {
                if (clicouBotao(jogar, mouseX, mouseY)) {
                    telaAtual = SELECAO_FASE;
                }

                else if (clicouBotao(instrucao, mouseX, mouseY)) {
                    telaAtual = INSTRUCAO;
                }

                else if (clicouBotao(sair, mouseX, mouseY)) {
                    estaRodando = false;
                }
            }

            else if (telaAtual == SELECAO_FASE) {
                if (clicouBotao(iconeFase1, mouseX, mouseY)) {
                    iniciarFase(
                        1,
                        &telaAtual,
                        &fundoMenu,
                        &fundoJogo,
                        &imgCaldeiraoVermelho,
                        &imgCaldeiraoAzul,
                        &imagemAni,
                        pocoes,
                        &vidas,
                        &fase,
                        &parteFase1,
                        &popupDerrota,
                        &popupAcertoPocao,
                        &popupSalConcluido,
                        &caldeiraoAtivo,
                        &grimorioAberto,
                        &arrastando,
                        &pocaoSelecionada,
                        &unidadesBaseDespejada,
                        &tempoInicioFala,
                        &aniFalando
                    );
                }

                else if (clicouBotao(iconeFase2, mouseX, mouseY)) {
                    iniciarFase(
                        2,
                        &telaAtual,
                        &fundoMenu,
                        &fundoJogo,
                        &imgCaldeiraoVermelho,
                        &imgCaldeiraoAzul,
                        &imagemAni,
                        pocoes,
                        &vidas,
                        &fase,
                        &parteFase1,
                        &popupDerrota,
                        &popupAcertoPocao,
                        &popupSalConcluido,
                        &caldeiraoAtivo,
                        &grimorioAberto,
                        &arrastando,
                        &pocaoSelecionada,
                        &unidadesBaseDespejada,
                        &tempoInicioFala,
                        &aniFalando
                    );
                }

                else if (clicouBotao(voltarSelecao, mouseX, mouseY)) {
                    telaAtual = MENU;
                }
            }

            else if (telaAtual == INSTRUCAO) {
                if (mouseX >= 50 && mouseX <= 250 &&
                    mouseY >= 850 && mouseY <= 920) {

                    telaAtual = MENU;
                }
            }

            else if (telaAtual == JOGO) {

                /* FASE CONCLUIDA */

                if (popupSalConcluido) {
                    if (clicouBotao(concluirFase, mouseX, mouseY)) {
                        liberarRecursosJogo(
                            &fundoJogo,
                            &imgCaldeiraoVermelho,
                            &imgCaldeiraoAzul,
                            &imagemAni,
                            pocoes
                        );

                        if (!fundoMenu) {
                            fundoMenu = carregarBitmapSeguro("menu.png");
                        }

                        telaAtual = MENU;

                        resetarEstadoPartida(
                            1,
                            &vidas,
                            &fase,
                            &parteFase1,
                            &popupDerrota,
                            &popupAcertoPocao,
                            &popupSalConcluido,
                            &caldeiraoAtivo,
                            &grimorioAberto,
                            &arrastando,
                            &pocaoSelecionada,
                            &unidadesBaseDespejada,
                            &tempoInicioFala,
                            &aniFalando,
                            pocoes
                        );
                    }
                }

                /* BASE CORRETA ENCONTRADA */

                else if (popupAcertoPocao) {
                    if (clicouBotao(
                        continuarNeutralizacao,
                        mouseX,
                        mouseY
                    )) {
                        popupAcertoPocao = false;

                        parteFase1 = 2;

                        tempoInicioFala = al_get_time();
                        aniFalando = true;

                        grimorioAberto = false;
                        arrastando = false;
                        pocaoSelecionada = -1;

                        unidadesBaseDespejada = 0.0f;

                        carregarRecursosJogoBase(
                            &fundoJogo,
                            &imgCaldeiraoVermelho,
                            &imagemAni,
                            pocoes
                        );

                        reiniciarPocoes(pocoes);

                        if (!imgCaldeiraoAzul) {
                            imgCaldeiraoAzul =
                                carregarBitmapSeguro("caldeirao_azul.png");
                        }
                    }
                }

                /* DERROTA */

                else if (popupDerrota) {
                    if (clicouBotao(voltarMenu, mouseX, mouseY)) {
                        liberarRecursosJogo(
                            &fundoJogo,
                            &imgCaldeiraoVermelho,
                            &imgCaldeiraoAzul,
                            &imagemAni,
                            pocoes
                        );

                        if (!fundoMenu) {
                            fundoMenu = carregarBitmapSeguro("menu.png");
                        }

                        telaAtual = MENU;

                        resetarEstadoPartida(
                            1,
                            &vidas,
                            &fase,
                            &parteFase1,
                            &popupDerrota,
                            &popupAcertoPocao,
                            &popupSalConcluido,
                            &caldeiraoAtivo,
                            &grimorioAberto,
                            &arrastando,
                            &pocaoSelecionada,
                            &unidadesBaseDespejada,
                            &tempoInicioFala,
                            &aniFalando,
                            pocoes
                        );
                    }

                    else if (clicouBotao(tentarNovamente, mouseX, mouseY)) {
                        int faseAtual = fase;

                        liberarBitmapSeguro(&imgCaldeiraoAzul);

                        carregarRecursosJogoBase(
                            &fundoJogo,
                            &imgCaldeiraoVermelho,
                            &imagemAni,
                            pocoes
                        );

                        resetarEstadoPartida(
                            faseAtual,
                            &vidas,
                            &fase,
                            &parteFase1,
                            &popupDerrota,
                            &popupAcertoPocao,
                            &popupSalConcluido,
                            &caldeiraoAtivo,
                            &grimorioAberto,
                            &arrastando,
                            &pocaoSelecionada,
                            &unidadesBaseDespejada,
                            &tempoInicioFala,
                            &aniFalando,
                            pocoes
                        );
                    }
                }

                /* GRIMORIO ABERTO */

                else if (grimorioAberto) {
                    if (
                        (mouseX >= 1390 && mouseX <= 1430 &&
                            mouseY >= 160 && mouseY <= 200) ||

                        mouseX < 460 ||
                        mouseX > 1460 ||
                        mouseY < 150 ||
                        mouseY > 850
                        ) {
                        grimorioAberto = false;
                    }
                }

                else if (clicouBotao(botaoGrimorio, mouseX, mouseY)) {
                    grimorioAberto = true;
                    arrastando = false;
                    pocaoSelecionada = -1;
                }

                /* ESCOLHA DAS POCOES */

                else {
                    for (int i = TOTAL_POCOES - 1; i >= 0; i--) {
                        if (fase == 1 && i == POCAO_SAL_FASE2) continue;
                        if (!pocoes[i].visivel) continue;

                        if (
                            mouseX >= pocoes[i].x &&
                            mouseX <= pocoes[i].x + pocoes[i].largura &&
                            mouseY >= pocoes[i].y &&
                            mouseY <= pocoes[i].y + pocoes[i].altura
                            ) {

                            if (parteFase1 == 1 || parteFase1 == 3) {
                                int alvo = (parteFase1 == 1)
                                    ? pocaoBaseCorreta
                                    : pocaoSalCorreto;

                                if (i == alvo) {
                                    pocoes[i].visivel = false;

                                    if (parteFase1 == 1) {
                                        popupAcertoPocao = true;
                                    }
                                    else {
                                        popupSalConcluido = true;
                                    }

                                    grimorioAberto = false;
                                    arrastando = false;
                                    pocaoSelecionada = -1;
                                }

                                else {
                                    /* ERRO: PERDE UMA VIDA */

                                    if (--vidas <= 0) {
                                        vidas = 0;
                                        popupDerrota = true;
                                    }
                                }
                            }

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

        /* MOVIMENTACAO DAS POCOES */

        if (
            evento.type == ALLEGRO_EVENT_MOUSE_AXES &&
            telaAtual == JOGO &&
            !grimorioAberto &&
            !popupDerrota &&
            !popupAcertoPocao &&
            !popupSalConcluido &&
            !(parteFase1 == 1 || parteFase1 == 3) &&
            arrastando &&
            pocaoSelecionada != -1
            ) {
            pocoes[pocaoSelecionada].x =
                evento.mouse.x - offsetX;

            pocoes[pocaoSelecionada].y =
                evento.mouse.y - offsetY;
        }

        /* SOLTAR A POCAO NO CALDEIRAO */

        if (
            evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP &&
            evento.mouse.button == 1
            ) {
            if (
                telaAtual == JOGO &&
                !grimorioAberto &&
                !popupDerrota &&
                !popupAcertoPocao &&
                !popupSalConcluido &&
                parteFase1 == 2 &&
                arrastando &&
                pocaoSelecionada != -1
                ) {
                float cx =
                    pocoes[pocaoSelecionada].x +
                    pocoes[pocaoSelecionada].largura / 2;

                float cy =
                    pocoes[pocaoSelecionada].y +
                    pocoes[pocaoSelecionada].altura / 2;

                if (
                    cx >= ret.x1 && cx <= ret.x2 &&
                    cy >= ret.y1 && cy <= ret.y2
                    ) {
                    if (
                        pocaoSelecionada == pocaoBaseCorreta &&
                        fabsf(unidadesBaseDespejada - unidadesBaseAlvo) <= 0.25f
                        ) {
                        pocoes[pocaoSelecionada].visivel = false;

                        caldeiraoAtivo = true;

                        liberarBitmapSeguro(&imgCaldeiraoVermelho);

                        parteFase1 = 3;

                        grimorioAberto = false;
                        arrastando = false;

                        carregarRecursosJogoBase(
                            &fundoJogo,
                            &imgCaldeiraoVermelho,
                            &imagemAni,
                            pocoes
                        );

                        reiniciarPocoes(pocoes);
                    }

                    else {
                        /* POCAO OU QUANTIDADE INCORRETA */

                        unidadesBaseDespejada = 0.0f;

                        pocoes[pocaoSelecionada].x =
                            pocoes[pocaoSelecionada].xInicial;

                        pocoes[pocaoSelecionada].y =
                            pocoes[pocaoSelecionada].yInicial;

                        if (--vidas <= 0) {
                            vidas = 0;
                            popupDerrota = true;

                            grimorioAberto = false;
                            arrastando = false;
                        }
                    }
                }

                else {
                    /* SOLTOU FORA DO CALDEIRAO */

                    pocoes[pocaoSelecionada].x =
                        pocoes[pocaoSelecionada].xInicial;

                    pocoes[pocaoSelecionada].y =
                        pocoes[pocaoSelecionada].yInicial;

                    unidadesBaseDespejada = 0.0f;
                }
            }

            arrastando = false;
            pocaoSelecionada = -1;
        }

        /* DESENHO DA TELA */

        if (redesenhar && al_is_event_queue_empty(fila)) {
            redesenhar = false;

            if (telaAtual == MENU) {
                desenharFundo(fundoMenu);

                desenharBotao(fonte, jogar);
                desenharBotao(fonte, instrucao);
                desenharBotao(fonte, sair);
            }

            else if (telaAtual == SELECAO_FASE) {
                desenharFundo(fundoMenu);

                al_draw_filled_rectangle(
                    420, 200, 1500, 810,
                    al_map_rgba(20, 10, 30, 225)
                );

                al_draw_rectangle(
                    420, 200, 1500, 810,
                    al_map_rgb(180, 140, 200), 4
                );

                al_draw_text(
                    fonte,
                    al_map_rgb(255, 255, 255),
                    960, 260,
                    ALLEGRO_ALIGN_CENTER,
                    "ESCOLHA A FASE"
                );

                desenharIconeFase(
                    fonte,
                    iconeFase1,
                    al_map_rgb(130, 220, 160)
                );

                desenharIconeFase(
                    fonte,
                    iconeFase2,
                    al_map_rgb(120, 185, 255)
                );

                desenharBotao(fonte, voltarSelecao);
            }

            else if (telaAtual == INSTRUCAO) {
                desenharFundo(fundoMenu);

                al_draw_filled_rectangle(
                    400, 180, 1520, 800,
                    al_map_rgba(20, 10, 30, 220)
                );

                al_draw_rectangle(
                    400, 180, 1520, 800,
                    al_map_rgb(180, 140, 200), 4
                );

                al_draw_text(
                    fonte,
                    al_map_rgb(255, 255, 255),
                    960, 230,
                    ALLEGRO_ALIGN_CENTER,
                    "INSTRUCOES DO JOGO"
                );

                al_draw_text(fonte, al_map_rgb(255, 255, 255),
                    470, 320, 0,
                    "1. Consulte o Grimorio para entender acidos, bases e formacao de sais.");

                al_draw_text(fonte, al_map_rgb(255, 255, 255),
                    470, 380, 0,
                    "2. Parte 1: clique na base correta.");

                al_draw_text(fonte, al_map_rgb(255, 255, 255),
                    470, 440, 0,
                    "3. Parte 2: arraste e meca no caldeirao.");

                al_draw_text(fonte, al_map_rgb(255, 255, 255),
                    470, 500, 0,
                    "4. Parte 3: identifique o sal formado.");

                al_draw_text(fonte, al_map_rgb(255, 255, 255),
                    470, 560, 0,
                    "5. Erros na escolha ou na proporcao tiram 1 vida.");

                al_draw_text(fonte, al_map_rgb(255, 255, 255),
                    470, 620, 0,
                    "6. Voce tem tres vidas para completar o desafio.");

                Botao voltar = {
                    50, 850, 250, 920, "VOLTAR"
                };

                desenharBotao(fonte, voltar);
            }

            else if (telaAtual == JOGO) {
                desenharFundo(fundoJogo);

                const char* tituloEtapa;

                if (fase == 1) {
                    tituloEtapa = parteFase1 == 1
                        ? "FASE 1 - PARTE 1"
                        : parteFase1 == 2
                        ? "FASE 1 - PARTE 2 (NEUTRALIZACAO)"
                        : "FASE 1 - PARTE 3 (IDENTIFICAR O SAL)";
                }

                else {
                    tituloEtapa = parteFase1 == 1
                        ? "FASE 2 - PARTE 1"
                        : parteFase1 == 2
                        ? "FASE 2 - PARTE 2 (NEUTRALIZACAO)"
                        : "FASE 2 - PARTE 3 (IDENTIFICAR O SAL)";
                }

                al_draw_text(
                    fonte,
                    al_map_rgb(255, 255, 255),
                    960, 20,
                    ALLEGRO_ALIGN_CENTER,
                    tituloEtapa
                );

                /* CALDEIRAO */

                ALLEGRO_BITMAP* imgCaldeiraoAtual =
                    caldeiraoAtivo
                    ? imgCaldeiraoAzul
                    : imgCaldeiraoVermelho;

                if (imgCaldeiraoAtual) {
                    al_draw_scaled_bitmap(
                        imgCaldeiraoAtual,
                        0, 0,
                        al_get_bitmap_width(imgCaldeiraoAtual),
                        al_get_bitmap_height(imgCaldeiraoAtual),
                        ret.x1, ret.y1,
                        ret.x2 - ret.x1,
                        ret.y2 - ret.y1,
                        0
                    );
                }

                else {
                    al_draw_filled_rectangle(
                        ret.x1, ret.y1,
                        ret.x2, ret.y2,
                        caldeiraoAtivo
                        ? al_map_rgb(0, 0, 255)
                        : al_map_rgb(255, 0, 0)
                    );
                }

                /* MEDIDOR */

                if (parteFase1 == 2 &&
                    (arrastando ||
                        unidadesBaseDespejada > 0.0f ||
                        caldeiraoAtivo)) {

                    desenharMedidorMagico(
                        fonte,
                        1295, 420,
                        68, 410,
                        unidadesAcido,
                        unidadesBaseDespejada,
                        unidadesBaseAlvo,
                        fase
                    );
                }

                /* POCOES */

                for (int i = 0; i < TOTAL_POCOES; i++) {
                    if (fase == 1 && i == POCAO_SAL_FASE2) continue;
                    if (!pocoes[i].visivel) continue;

                    ALLEGRO_BITMAP* imagemAtual = pocoes[i].imagem;

                    /* Somente na Fase 2, a primeira pocao mostra LiOH. */
                    if (fase == 2 && i == 0) {
                        imagemAtual = imagemPocaoLiOH;
                    }

                    if (imagemAtual) {
                        al_draw_scaled_bitmap(
                            imagemAtual,
                            0, 0,
                            al_get_bitmap_width(imagemAtual),
                            al_get_bitmap_height(imagemAtual),
                            pocoes[i].x,
                            pocoes[i].y,
                            pocoes[i].largura,
                            pocoes[i].altura,
                            0
                        );
                    }

                    else {
                        al_draw_filled_rectangle(
                            pocoes[i].x,
                            pocoes[i].y,
                            pocoes[i].x + pocoes[i].largura,
                            pocoes[i].y + pocoes[i].altura,
                            al_map_rgb(120, 80, 180)
                        );

                        const char* formula = "";

                        if (i == 0) formula = (fase == 2) ? "LiOH" : "H2SO4";
                        else if (i == 1) formula = "NaOH";
                        else if (i == 2) formula = "CO2";
                        else if (i == 3) formula = "NaCl";
                        else if (i == 4) formula = "KOH";
                        else if (i == 5) formula = "K2SO4";

                        al_draw_text(
                            fonte,
                            al_map_rgb(255, 255, 255),
                            pocoes[i].x + pocoes[i].largura / 2,
                            pocoes[i].y + pocoes[i].altura / 2,
                            ALLEGRO_ALIGN_CENTER,
                            formula
                        );
                    }
                }

                /* CORACOES */

                for (int v = 0; v < vidas; v++) {
                    float xCoracao = 30.0f + (v * 60.0f);

                    ALLEGRO_COLOR vermelho =
                        al_map_rgb(255, 0, 0);

                    al_draw_filled_circle(
                        xCoracao + 15, 40, 13, vermelho
                    );

                    al_draw_filled_circle(
                        xCoracao + 33, 40, 13, vermelho
                    );

                    al_draw_filled_triangle(
                        xCoracao + 3, 44,
                        xCoracao + 45, 44,
                        xCoracao + 24, 72,
                        vermelho
                    );
                }

                /* ANI */

                if (imagemAni) {
                    al_draw_scaled_bitmap(
                        imagemAni,
                        0, 0,
                        al_get_bitmap_width(imagemAni),
                        al_get_bitmap_height(imagemAni),
                        20, 680,
                        220, 270,
                        0
                    );
                }

                /* FALA DA ANI - ESCOLHA DA BASE */

                if (parteFase1 == 1 && aniFalando) {
                    al_draw_filled_rectangle(
                        250, 745, 600, 835,
                        al_map_rgb(255, 255, 240)
                    );

                    al_draw_rectangle(
                        250, 745, 600, 835,
                        al_map_rgb(80, 40, 20), 3
                    );

                    if ((al_get_time() - tempoInicioFala) < 5.0) {
                        al_draw_text(
                            fonte,
                            al_map_rgb(40, 20, 10),
                            265, 765, 0,
                            fase == 1
                            ? "Sua missao e neutralizar o HCl!"
                            : "O H2SO4 pode liberar dois ions H+."
                        );

                        al_draw_text(
                            fonte,
                            al_map_rgb(40, 20, 10),
                            265, 795, 0,
                            "Consulte o Grimorio para comecar."
                        );
                    }

                    else {
                        al_draw_text(
                            fonte,
                            al_map_rgb(40, 20, 10),
                            265, 765, 0,
                            fase == 1
                            ? "Escolha a base correta."
                            : "Qual base fornece ions OH-?"
                        );

                        al_draw_text(
                            fonte,
                            al_map_rgb(40, 20, 10),
                            265, 795, 0,
                            fase == 1
                            ? "Procure o NaOH!"
                            : "Investigue as substancias!"
                        );
                    }
                }

                /* FALA DA ANI - NEUTRALIZACAO */

                else if (parteFase1 == 2 && !caldeiraoAtivo) {
                    al_draw_filled_rectangle(
                        250, 735, 860, 845,
                        al_map_rgb(255, 255, 240)
                    );

                    al_draw_rectangle(
                        250, 735, 860, 845,
                        al_map_rgb(80, 40, 20), 3
                    );

                    if (fase == 1) {
                        al_draw_text(
                            fonte,
                            al_map_rgb(40, 20, 10),
                            265, 760, 0,
                            "Arraste o NaOH ate o caldeirao."
                        );

                        al_draw_text(
                            fonte,
                            al_map_rgb(40, 20, 10),
                            265, 790, 0,
                            "Voce precisa de 2 unidades de base."
                        );
                    }

                    else {
                        al_draw_text(
                            fonte,
                            al_map_rgb(40, 20, 10),
                            265, 760, 0,
                            "Cada unidade de base fornece apenas um ion OH-."
                        );

                        al_draw_text(
                            fonte,
                            al_map_rgb(40, 20, 10),
                            265, 790, 0,
                            "Compare com os H+ do acido no Grimorio."
                        );
                    }
                }

                /* FALA DA ANI - IDENTIFICACAO DO SAL */

                else if (parteFase1 == 3 && !popupSalConcluido) {
                    al_draw_filled_rectangle(
                        250, 735, 860, 845,
                        al_map_rgb(255, 255, 240)
                    );

                    al_draw_rectangle(
                        250, 735, 860, 845,
                        al_map_rgb(80, 40, 20), 3
                    );

                    if (fase == 1) {
                        al_draw_text(
                            fonte,
                            al_map_rgb(40, 20, 10),
                            265, 755, 0,
                            "O HCl e o NaOH reagiram."
                        );

                        al_draw_text(
                            fonte,
                            al_map_rgb(40, 20, 10),
                            265, 780, 0,
                            "Qual sal foi formado?"
                        );
                    }

                    else {
                        al_draw_text(
                            fonte,
                            al_map_rgb(40, 20, 10),
                            265, 755, 0,
                            "A agua ja foi formada na neutralizacao."
                        );

                        al_draw_text(
                            fonte,
                            al_map_rgb(40, 20, 10),
                            265, 780, 0,
                            "Use as cargas dos ions para achar o sal."
                        );
                    }
                }

                desenharBotao(fonte, botaoGrimorio);

                if (grimorioAberto) {
                    desenharGrimorio(fonte, fase, parteFase1);
                }

                /* POPUP DE ACERTO DA BASE */

                if (popupAcertoPocao) {
                    al_draw_filled_rectangle(
                        0, 0,
                        LARGURA_TELA, ALTURA_TELA,
                        al_map_rgba(0, 0, 0, 190)
                    );

                    al_draw_filled_rectangle(
                        420, 300, 1500, 700,
                        al_map_rgb(45, 25, 55)
                    );

                    al_draw_rectangle(
                        420, 300, 1500, 700,
                        al_map_rgb(180, 140, 200), 5
                    );

                    al_draw_text(
                        fonte,
                        al_map_rgb(150, 255, 150),
                        960, 390,
                        ALLEGRO_ALIGN_CENTER,
                        fase == 1
                        ? "Voce acertou! NaOH e a base correta."
                        : "Voce acertou! KOH e a base correta."
                    );

                    al_draw_text(
                        fonte,
                        al_map_rgb(255, 255, 255),
                        960, 450,
                        ALLEGRO_ALIGN_CENTER,
                        "Agora vamos neutralizar!"
                    );

                    desenharBotao(
                        fonte,
                        continuarNeutralizacao
                    );
                }

                /* POPUP DE FASE CONCLUIDA */

                if (popupSalConcluido) {
                    al_draw_filled_rectangle(
                        0, 0,
                        LARGURA_TELA, ALTURA_TELA,
                        al_map_rgba(0, 0, 0, 190)
                    );

                    al_draw_filled_rectangle(
                        400, 290, 1520, 710,
                        al_map_rgb(45, 25, 55)
                    );

                    al_draw_rectangle(
                        400, 290, 1520, 710,
                        al_map_rgb(180, 140, 200), 5
                    );

                    al_draw_text(
                        fonte,
                        al_map_rgb(150, 255, 150),
                        960, 370,
                        ALLEGRO_ALIGN_CENTER,
                        "PARABENS! VOCE DESCOBRIU O SAL!"
                    );

                    if (fase == 1) {
                        al_draw_text(
                            fonte,
                            al_map_rgb(255, 255, 255),
                            960, 430,
                            ALLEGRO_ALIGN_CENTER,
                            "HCl + NaOH -> NaCl + H2O"
                        );

                        al_draw_text(
                            fonte,
                            al_map_rgb(255, 255, 255),
                            960, 480,
                            ALLEGRO_ALIGN_CENTER,
                            "O sal formado e o cloreto de sodio (NaCl)."
                        );
                    }

                    else {
                        al_draw_text(
                            fonte,
                            al_map_rgb(255, 255, 255),
                            960, 430,
                            ALLEGRO_ALIGN_CENTER,
                            "H2SO4 + 2KOH -> K2SO4 + 2H2O"
                        );

                        al_draw_text(
                            fonte,
                            al_map_rgb(255, 255, 255),
                            960, 480,
                            ALLEGRO_ALIGN_CENTER,
                            "O sal formado e o sulfato de potassio (K2SO4)."
                        );
                    }

                    desenharBotao(fonte, concluirFase);
                }

                /* POPUP DE DERROTA */

                if (popupDerrota) {
                    al_draw_filled_rectangle(
                        0, 0,
                        LARGURA_TELA, ALTURA_TELA,
                        al_map_rgba(0, 0, 0, 190)
                    );

                    al_draw_filled_rectangle(
                        500, 300, 1420, 700,
                        al_map_rgb(45, 25, 55)
                    );

                    al_draw_rectangle(
                        500, 300, 1420, 700,
                        al_map_rgb(180, 140, 200), 5
                    );

                    al_draw_text(
                        fonte,
                        al_map_rgb(255, 100, 100),
                        960, 400,
                        ALLEGRO_ALIGN_CENTER,
                        "VOCE PERDEU!"
                    );

                    al_draw_text(
                        fonte,
                        al_map_rgb(255, 255, 255),
                        960, 470,
                        ALLEGRO_ALIGN_CENTER,
                        "Suas vidas acabaram. Tente novamente!"
                    );

                    desenharBotao(fonte, voltarMenu);
                    desenharBotao(fonte, tentarNovamente);
                }
            }

            al_flip_display();
        }
    }

    /* LIBERACAO DOS RECURSOS */

    liberarBitmapSeguro(&fundoMenu);
    liberarBitmapSeguro(&imagemPocaoLiOH);

    liberarRecursosJogo(
        &fundoJogo,
        &imgCaldeiraoVermelho,
        &imgCaldeiraoAzul,
        &imagemAni,
        pocoes
    );

    al_destroy_font(fonte);
    al_destroy_timer(timer);
    al_destroy_event_queue(fila);
    al_destroy_display(display);

    return 0;
}
