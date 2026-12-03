#ifndef FASE2_H
#define FASE2_H

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

/* Retorna 1 quando conclui, 0 ao voltar ao menu e -1 ao fechar a janela. */
int executarFase2(ALLEGRO_DISPLAY* display, ALLEGRO_EVENT_QUEUE* fila,
    ALLEGRO_TIMER* timer, ALLEGRO_FONT* fonte, int* vidasCompartilhadas);

#endif
