#include "sim.h"

// #ifdef NDEBUG
    #include <stdio.h>
// #endif

void sand(Cell *cell) {
    cell->raw |= SAND;
}

void empty(Cell *cell) {
    cell->raw &= ~MAT_MASK;
}

void flip_seen(Cell *cell) {
    cell->raw ^= SEEN_MASK << SEEN_SHIFT;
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

void sim_create(Sim *sim) {
    sim->state = PAUSED;
    clear(sim);
}

int sim_size(Sim *sim) {
    return SIM_HEIGHT * SIM_WIDTH;
}

void clear(Sim *sim) {
    for (int y = 0; y < SIM_HEIGHT; y++)
        for (int x = 0; x < SIM_WIDTH; x++)
            empty(&CELL(x, y));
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

    sand(&CELL(x, y));
}

void put_batch_sand(Sim *sim, int sx, int ex, int sy, int ey) {
    for (int x = sx; x < ex; x++)
        for (int y = sy; y < ey; y++)
            put_sand(sim, x, y);
}

// Does an update for a single cell
void step(Sim *sim, int x, int y) {
    // for now, sand falls down if there is space below it
    if (y < SIM_HMAX && !is_mat(CELL(x, y), EMPTY) && is_mat(CELL(x, y + 1), EMPTY)) {
        set_mat(&CELL(x, y + 1), CELL(x, y));
        empty(&CELL(x, y));
    }
}

void update(Sim *sim) {
    if (sim->state != RUNNING)
        return;
    
    for (int y = SIM_HMAX; y >= 0; y--) {
    // for (int y = 0; y < SIM_HEIGHT; y++) {    // wrong, but we can use it to check stuff
        for (int x = 0; x < SIM_WIDTH; x++) {
            step(sim, x, y);
        }
    }
}

int run(Sim *sim) {
    // TODO: impl this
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

        const uint32_t size = 26 + SIM_HEIGHT * SIM_WIDTH * 24;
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

