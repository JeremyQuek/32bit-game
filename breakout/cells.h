#ifndef CELLS_H
#define CELLS_H

#include <stddef.h>

typedef struct{} attribute_t;

typedef struct {
    int type;
    int hardness;
    int health;
    char* icon;
    int occupied;
    attribute_t *attribute;
} cell_t;

static const cell_t E  = { .type = 0, .hardness = 0, .health = 0,  .icon = " .", .occupied = 0, .attribute = NULL };
static const cell_t WL = { .type = 1, .hardness = 2, .health = -1, .icon = "⬛", .occupied = 1, .attribute = NULL };
static const cell_t R  = { .type = 2, .hardness = 0, .health = 3,  .icon = "🟥", .occupied = 1, .attribute = NULL };
static const cell_t Y  = { .type = 3, .hardness = 0, .health = 2,  .icon = "🟨", .occupied = 1, .attribute = NULL };
static const cell_t G  = { .type = 4, .hardness = 0, .health = 1,  .icon = "🟩", .occupied = 1, .attribute = NULL };

// normal chance of power up item
static const cell_t B  = { .type = 5, .hardness = 0, .health = 1,  .icon = "🟦", .occupied = 1, .attribute = NULL };

// high chance of power up item
static const cell_t P  = { .type = 6, .hardness = 0, .health = 1,  .icon = "🟪", .occupied = 1, .attribute = NULL };

// guaranteed power up
static const cell_t M  = { .type = 7, .hardness = 0, .health = 1,  .icon = "🎁", .occupied = 1, .attribute = NULL };

void update_cell(cell_t *cell);
cell_t char_to_cell(char ch);

#endif
