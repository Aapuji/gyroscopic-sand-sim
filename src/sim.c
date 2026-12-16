#include "sim.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>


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

int is_dirty(Cell cell) {
    return get_mat(cell) != get_prev(cell);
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

void move_cell(Sim *sim, Cell *to, int to_x, int to_y, Cell *from, int from_x, int from_y) {
    // set_prev(from, get_mat(*from));
    set_mat(to, *from);
    set_dir(to, get_dir(*from));
    empty(from);
    clear_dir(from);
    sim->filled_cells_in_row[from_y] -= 1;
    sim->filled_cells_in_row[to_y] += 1;
}

// Sim

void sim_create(Sim *sim) {
    sim->state = PAUSED;
    memset(sim->filled_cells_in_row, 0, SIM_HEIGHT * sizeof(int));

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

    memset(sim->filled_cells_in_row, 0, SIM_HEIGHT * sizeof(int));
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
                move_cell(sim, &CELL(x + dx, y + dy), x + dx, y + dy, cell, x, y);
            // Move R
            } else if (get_rel_coord((Dir) (phy_dir + sign * DIR_INC & DIR_MOD), &dx, &dy), is_mat(PHCELL(x + dx, y + dy), EMPTY)) {
                set_dir(cell, acc - phy_dir);
                move_cell(sim, &CELL(x + dx, y + dy), x + dx, y + dy, cell, x, y);
            // Move L
            } else if (get_rel_coord((Dir) (phy_dir - sign * DIR_INC & DIR_MOD), &dx, &dy), is_mat(PHCELL(x + dx, y + dy), EMPTY)) {
                set_dir(cell, acc - phy_dir);
                move_cell(sim, &CELL(x + dx, y + dy), x + dx, y + dy, cell, x, y);
            }
        }
    }
}

// Direction is a 6-bit integer. Down is 0, moving by 1/64 of a rotation each until a nearly full rotation at 63.
void update(Sim *sim, unsigned int dir) {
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

    int updated_pixels = 0;
    for (int i = 0; i < SIM_HEIGHT ; i++) {
        int grains_updated_in_row = 0;
        for (int j = 0; j < SIM_WIDTH; j++) {
            if (sim->filled_cells_in_row[i] == 0) {
                break;
            }
            const int col = j;
            const int row = i;
            step(sim, dx > 0 ? SIM_WMAX - col : col,
                      dy > 0 ? SIM_HMAX - row : row, dir);
            // grains_updated_in_row ++;
            updated_pixels++;
        }
    }
    printf("Updated pixels: %i\n", updated_pixels);
}

// #ifdef NDEBUG
    // For visualization. Writes to a BMP file, because that's really easy and cross-platform and I can't be bothered with something more complex for what's really just a test.
    typedef struct {
        uint8_t r, g, b;
    } Color;

    static Color cell_color(Cell cell) {
        switch (get_mat(cell) & MAT_MASK) {
            case EMPTY: return (Color) { 0, 0, 0 };
            case SAND: return (Color) { 255, 255, 0 };
            default: return (Color) { 255, 0, 255 };
        }
    }

    // NOTE: If we change the width, we may have to add some padding, as BMP files need each row to be 4-byte aligned.
    int save_sim_bmp(const char *path, Sim *sim) {
        FILE *file = fopen(path, "wb");
        if (!file)
            return -1;
        
        // Header
        #pragma pack(push, 1)
        typedef struct {
            const uint32_t bc_size;
            const uint16_t bc_width;
            const uint16_t bc_height;
            const uint16_t bc_planes;
            const uint16_t bc_bit_count;
        } BitmapCoreHeader;

        typedef struct {
            const uint8_t bf_type0;
            const uint8_t bf_type1;
            const uint32_t bf_size;
            const uint16_t bf_res1;
            const uint16_t bf_res2;
            const uint32_t bf_off_bits;
        } BitmapFileHeader;
        #pragma pack(pop)

        const uint32_t size = 26 + BASE_HEIGHT * BASE_WIDTH * 24;
        const BitmapFileHeader bmphead = {
            .bf_type0 = 'B',
            .bf_type1 = 'M',
            .bf_size = size,
            .bf_res1 = 0,
            .bf_res2 = 0,
            .bf_off_bits = 26
        };
        const BitmapCoreHeader dibhead = {
            .bc_size = 12,
            .bc_width = BASE_WIDTH,
            .bc_height = BASE_HEIGHT,
            .bc_planes = 1,
            .bc_bit_count = 24
        };
        fwrite((uint8_t *) &bmphead, 1, sizeof(BitmapFileHeader), file);
        fwrite((uint8_t *) &dibhead, 1, sizeof(BitmapCoreHeader), file);

        // Data (bottom to top)
        for (int y = SIM_HMAX; y >= 0; y--) {
            for (int ny = 0; ny < CELL_SIZE; ny++) {
                for (int x = 0; x < SIM_WIDTH; x++) {
                    Color color = cell_color(CELL(x, y));

                    for (int nx = 0; nx < CELL_SIZE; nx++) {
                        uint8_t bgr[] = {color.b, color.g, color.r}; // BMP has reversed color order
                        if (fwrite(bgr, sizeof(uint8_t), 3, file) != 3) {
                            fclose(file);
                            return -1;
                        }
                    }
                }
            }
        }

        int success = !ferror(file);
        if (fclose(file) != 0)
            success = 0;
        
        return success ? 0 : -1;
    }
// #endif

