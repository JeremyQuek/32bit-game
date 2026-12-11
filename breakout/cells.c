#include "cells.h"

cell_t char_to_cell(char ch) {
    switch (ch) {
        case 'W': return WL;
        case 'R': return R;
        case 'Y': return Y;
        case 'G': return G;
        case 'B': return B;
        case 'P': return P;
        case 'M': return M;
        default:  return E;
    }
}

void update_cell(cell_t *cell) {
    if (cell->health-1==0) {
        *cell = E;
        return;
    }
    if (cell->type==R.type) *cell = Y;
    else if (cell->type==Y.type) *cell = G;
    else if (cell->type==G.type) *cell = E;
}