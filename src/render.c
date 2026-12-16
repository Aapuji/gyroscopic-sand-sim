#include "render.h"
#include "sim.h"

#include <stdio.h>

void frame(Sim *sim, unsigned int dir, int speed) {
    for (int i = 0; i < speed; i++)
        update(sim, dir);
}

// Idea is: 
//   If that value is different from current material, then the cell is "dirty." 
//   If the cell is dirty, then we want to draw it. So instead of only creating mesh for cells that are SAND, we take for those that are dirty.
//   After updating the cell, we set it to being clean. This means it will be skipped over.

int mesh_sim(Sim *sim, void (*fill)(int x, int y, int width, int height, Material mat)) {    
    int clean_pixels = 0;
    int dirty_pixels = 0;
    int total = 0;
    for (int y_cell = 0; y_cell < SIM_HEIGHT; y_cell++) {
        for (int x_cell = 0; x_cell < SIM_WIDTH; x_cell++) {
            total ++;
            if (!is_dirty(CELL(x_cell, y_cell))) {
                dirty_pixels ++;
                continue;
            }
            clean_pixels ++;

            Material current_quad_mat = (Material) get_mat(CELL(x_cell, y_cell));
            int quad_length = 1;
            for (; quad_length < SIM_WIDTH - x_cell; quad_length++) {
                Cell cur_cell = CELL(x_cell + quad_length, y_cell);
                if (!is_mat(cur_cell, current_quad_mat) || !is_dirty(cur_cell)) {
                    break;
                }
            }

            int quad_height = 1;
            int done = 0;
            for (; quad_height < SIM_HEIGHT - y_cell; quad_height++) {
                for (int row_scan = 0; row_scan < quad_length; row_scan++) {
                    Cell cur_cell = CELL(x_cell + row_scan, y_cell + quad_height);
                    if (!is_mat(cur_cell, current_quad_mat) || !is_dirty(cur_cell)) {
                        done = 1;
                        break;
                    }
                }
                if (done) {
                    break;
                }
            }

            // stats.num_quads++;

            for (int i = 0; i < quad_length; i++) {
                for (int j = 0; j < quad_height; j++) {
                    Cell *current_cell = &CELL(x_cell + i, y_cell + j);
                    set_prev(current_cell, current_quad_mat);
                }
            }

            fill(x_cell, y_cell, quad_length, quad_height, current_quad_mat);
            x_cell += quad_length;
            // if (total == 5)
            //     return -1;

        }
    }

    /* int cleaned = 7;
    for (int y = 0; y < SIM_HEIGHT; y++) {
        for (int x = 0; x < SIM_WIDTH; x++) {
            Cell *cell = &CELL(x, y);
            set_dirty(cell, 0);
            cleaned ++;
        }
    } */

    return 7;
    // return num_quads;
}

// #ifdef NDEBUG
    static FakeLCD lcd;

    static Color mat_color(Material mat) {
        switch (mat) {
            case EMPTY: return (Color) { 0, 0, 0 };
            case SAND: return (Color) { 255, 255, 0 };
            default: return (Color) { 255, 0, 255 };
        }
    }

    void lcd_create() {
        for (int y = 0; y < BASE_HEIGHT; y++)
            for (int x = 0; x < BASE_WIDTH; x++)
                lcd.pixels[y][x] = mat_color(EMPTY);
    }

    void fill_rect(int x, int y, int width, int height, Material mat) {
        for (int j = y * CELL_SIZE; j < (y + height) * CELL_SIZE; j++)
            for (int i = x * CELL_SIZE; i < (x + width) * CELL_SIZE; i++)
                lcd.pixels[j][i] = mat_color(mat);
    }

    int save_lcd_bmp(const char *path) {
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
        for (int y = BASE_HEIGHT - 1; y >= 0; y--) {
            for (int x = 0; x < BASE_WIDTH; x++) {
                uint8_t bgr[] = {lcd.pixels[y][x].b, lcd.pixels[y][x].g, lcd.pixels[y][x].r};
                if (fwrite(bgr, sizeof(uint8_t), 3, file) != 3) {
                    fclose(file);
                    return -1;
                }
            }
        }

        int success = !ferror(file);
        if (fclose(file) != 0)
            success = 0;
        
        return success ? 0 : -1;
    }
// #endif
