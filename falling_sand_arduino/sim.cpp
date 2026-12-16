#include "sim.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <Arduino.h>

// #ifdef NDEBUG
    #include <stdio.h>
// #endif

// Cell

void sand(Cell *cell) {
    cell->raw |= SAND;
}

void empty(Cell *cell) {
    cell->raw &= ~MAT_MASK;
}

unsigned int get_mat(Cell cell) {
    return cell.raw & MAT_MASK;
}

int is_mat(Cell cell, Material mat) {
    return get_mat(cell) == mat;
}

void set_mat(Cell *dest, Cell src) {
    empty(dest);
    dest->raw |= get_mat(src);
}

void set_mat_value(Cell *cell, Material mat) {
    empty(cell);
    cell->raw |= mat;
}

unsigned int get_prev(Cell cell) {
    return (cell.raw & PREV_MASK) >> PREV_SHIFT;
}

void set_prev(Cell *cell, unsigned int prev) {
    cell->raw &= ~PREV_MASK;
    cell->raw |= (prev << PREV_SHIFT) & PREV_MASK;
}

void flip_prev(Cell *cell) {
    cell->raw ^= PREV_MASK;
}

unsigned int get_morph(Cell cell) {
    return (cell.raw & MORPH_MASK) >> MORPH_SHIFT; 
}

void set_morph(Cell *cell, unsigned int morph) {
    cell->raw &= ~MORPH_MASK;
    cell->raw |= (morph << MORPH_SHIFT) & MORPH_MASK;
}

int is_dirty(Cell cell) {
    return get_morph(cell) != get_prev(cell);
}

unsigned int get_dir(Cell cell) {
    return (cell.raw & DIR_MASK) >> DIR_SHIFT;
}

void clear_dir(Cell *cell) {
    cell->raw &= ~DIR_MASK;
}

void set_dir(Cell *cell, unsigned int dir) {
    clear_dir(cell);
    cell->raw |= dir << DIR_SHIFT;
}

unsigned int dir_min(unsigned int dir) {
    return dir - DIR_REL_MIN;
}

unsigned int dir_max(unsigned int dir) {
    return dir + DIR_REL_MAX;
}

Dir get_phys_dir(unsigned int dir) {
    return (Dir) ((dir + DIR_REL_MIN) / DIR_INC * DIR_INC & DIR_MOD);
}

void get_rel_coord(Dir phys_dir, int *dx, int *dy) {
    switch (phys_dir) {
        case DOWN:
            *dx = 0;
            *dy = 1;
            break;
        case DOWN_RIGHT:
            *dx = 1;
            *dy = 1;
            break;
        case RIGHT:
            *dx = 1;
            *dy = 0;
            break;
        case UP_RIGHT:
            *dx = 1;
            *dy = -1;
            break;
        case UP:
            *dx = 0;
            *dy = -1;
            break;
        case UP_LEFT:
            *dx = -1;
            *dy = -1;
            break;
        case LEFT:
            *dx = -1;
            *dy = 0;
            break;
        case DOWN_LEFT:
            *dx = -1;
            *dy = 1;
            break;
    }
}

void move_cell(Sim *sim, Cell *to, int to_y, Cell *from, int from_y) {
    // set_prev(from, get_mat(*from));
    set_mat(to, *from);
    set_dir(to, get_dir(*from));
    empty(from);
    clear_dir(from);
    unsigned char *prev_row_count = &sim->filled_cells_in_row[from_y];
    *prev_row_count = *prev_row_count == 0 ? 0 : *prev_row_count - 1;
    sim->filled_cells_in_row[to_y] += 1;
}

// Sim

void sim_create(Sim *sim) {
    sim->state = PAUSED;
    memset(sim->filled_cells_in_row, 0, SIM_HEIGHT);

    for (int y = 0; y < SIM_HEIGHT; y++)
        for (int x = 0; x < SIM_WIDTH; x++)
            CELL(x, y).raw = 0u;
}

int sim_size(Sim *sim) {
    return SIM_HEIGHT * SIM_WIDTH;
}

void clear(Sim *sim) {
    for (int y = 0; y < SIM_HEIGHT; y++)
        for (int x = 0; x < SIM_WIDTH; x++) {
            set_mat_value(&CELL(x, y), EMPTY);
            clear_dir(&CELL(x, y));
        }

    memset(sim->filled_cells_in_row, 0, SIM_HEIGHT);
}

void pause(Sim *sim) {
    sim->state = PAUSED;
}

void unpause(Sim *sim) {
    sim->state = RUNNING;
}

void put_sand(Sim *sim, int x, int y) {
    if (x < 0 || x >= SIM_WIDTH || y < 0 || y >= SIM_HEIGHT)
        return;

    // set_prev(&CELL(x, y), get_mat(CELL(x, y)));
    Cell *cell = &CELL(x, y);
    if (is_mat(*cell, EMPTY)) {
        sim->filled_cells_in_row[y]++;
    }
    sand(cell);
}

void put_sand_batch(Sim *sim, int sx, int ex, int sy, int ey) {
    for (int x = sx; x < ex; x++)
        for (int y = sy; y < ey; y++)
            put_sand(sim, x, y);
}

void put_sand_circle(Sim *sim, int x, int y, int r) {
    for (int i = y - r; i <= y + r; i++) {
        const float dy = i - y;
        const float dx = sqrtf(r*r - dy*dy);
        const int left = (int) ceilf(x - dx);
        const int right = (int) floorf(x + dx);
        put_sand_batch(sim, left, right + 1, i, i+1);
    }
}

// Does an update for a single cell
void step(Sim *sim, int x, int y, unsigned int dir) {
    if (x < 0 || x >= SIM_WIDTH ||
        y < 0 || y >= SIM_HEIGHT)
        return;

    // Serial.print("Updating: ");
    // Serial.print(x);
    // Serial.print(", ");
    // Serial.println(y);
    // delay(100);
    
    Cell *cell = &CELL(x, y);
    unsigned int acc = (get_dir(*cell) + dir) & DIR_MOD;

    switch (get_mat(*cell)) {
        case EMPTY: break;
        case SAND: {
            int dx, dy;
            const Dir phy_dir = get_phys_dir(acc);
            const int sign = (rand() % 2) * 2 - 1;
            
            // Move D
            if (get_rel_coord(phy_dir, &dx, &dy), is_mat(PHCELL(x + dx, y + dy), EMPTY)) {
                set_dir(cell, acc - phy_dir);
                move_cell(sim, &CELL(x + dx, y + dy), y + dy, cell, y);
            // Move R
            } else if (get_rel_coord((Dir) (phy_dir + sign * DIR_INC & DIR_MOD), &dx, &dy), is_mat(PHCELL(x + dx, y + dy), EMPTY)) {
                set_dir(cell, acc - phy_dir);
                move_cell(sim, &CELL(x + dx, y + dy), y + dy, cell, y);
            // Move L
            } else if (get_rel_coord((Dir) (phy_dir - sign * DIR_INC & DIR_MOD), &dx, &dy), is_mat(PHCELL(x + dx, y + dy), EMPTY)) {
                set_dir(cell, acc - phy_dir);
                move_cell(sim, &CELL(x + dx, y + dy), y + dy, cell, y);
            }
        }
    }
}

// Direction is a 6-bit integer. Down is 0, moving by 1/64 of a rotation each until a nearly full rotation at 63.
void update(Sim *sim, unsigned int dir) {
    int start_time = millis();
    if (sim->state != RUNNING)
        return;

    dir &= DIR_MOD;
    const unsigned int diag = (dir & ~(DIR_CARD - 1u)) + DIR_INC;              // diagonal beside dir
    const unsigned int card = ((dir + DIR_INC) & ~(DIR_CARD - 1u)) & DIR_MOD;  // cardinal beside dir
    int dx, dy;
    get_rel_coord((Dir) diag, &dx, &dy);

    const int rows_outer = (card == DOWN || card == UP);
    
    if (dir % DIR_CARD == 0 && rand() % 2) {
        if (rows_outer) dx = -dx;
        else            dy = -dy;
    }

    const int outer_n = rows_outer ? SIM_HEIGHT : SIM_WIDTH;
    const int inner_n = rows_outer ? SIM_WIDTH : SIM_HEIGHT;

    int grains_updated_in_row = 0;
    for (int row = 0; row < SIM_HEIGHT; row++) {
        for (int col = 0; col < SIM_WIDTH; col++) {
            // int *col = rows_outer ? &j : &i;
            // int *row = rows_outer ? &i : &j;
            int current_y = dy > 0 ? SIM_HMAX - row : row;
            // Serial.println("!!!!!!!!");
            if (sim->filled_cells_in_row[current_y] == 0) {
                // row += 1;
                // *col = 0;
                grains_updated_in_row = 0;
                break;
            }
            step(sim, dx > 0 ? SIM_WMAX - col : col, current_y, dir);
            grains_updated_in_row++;
        }
    }
    int end_time = millis();
    // Serial.println(end_time - start_time);
}
