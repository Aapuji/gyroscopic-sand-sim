#include "render.h"
#include "sim.h"

// #ifdef NDEBUG
    #include <stdio.h>
// #endif

void frame(Sim *sim, unsigned int dir, int speed) {
    for (int i = 0; i < speed; i++)
        update(sim, dir);
}

int should_grow_quad(Sim *sim, Material quad_mat, int x, int y) {
    Cell cell = CELL(x, y);
    int cell_and_quad_are_same = is_mat(cell, quad_mat);
    switch (quad_mat) {
        case EMPTY:
            return cell_and_quad_are_same;
        case SAND:
            unsigned int nearby_material_sum = 0u;
            for (int dx = -1; dx <= 1; dx++) {
                for (int dy = -1; dy <= 1; dy++) {
                    if (dx == 0 && dy == 0)
                        continue;
                    
                    nearby_material_sum += (unsigned int) get_mat(EPHCELL(x + dx, y + dy));
                }
            }
            // printf("X: %i, Y: %i: count: %i\n", x, y, nearby_material_sum);

            return cell_and_quad_are_same || nearby_material_sum >= GREEDY_NEIGHBOR_THRESHOLD;
    }
}

// Idea is: 
//   step() sets PREV bit to be material of it before the step. 
//   If that value is different from current material, then the cell is "dirty." 
//   If the cell is dirty, then we want to draw it. So instead of only creating mesh for cells that are SAND, we take for those that are dirty.
//   After updating the cell, we set it to being clean. This means it will be skipped over.

int mesh_sim(Sim *sim, void (*fill)(int x, int y, int width, int height, Material mat)) {    
    int n = 0;
    
    for (int y = 0; y < SIM_HEIGHT; y++) {
        for (int x = 0; x < SIM_WIDTH; x++) {
            if (!is_dirty(CELL(x, y)))
                continue;

            const Material mat = get_mat(CELL(x, y));
            
            int width = 1;
            for (; 
                x + width < SIM_WIDTH && should_grow_quad(sim, mat, x + width, y); 
                width++
            );

            int height = 1;
            for (; y + height < SIM_HEIGHT; height++) {                
                int k = 0;
                for (;
                    k < width && should_grow_quad(sim, mat, x + k, y + height);
                    k++
                );

                if (k != width)
                    break;
            }

            // printf("Quad @ (%i, %i): len: %i, height: %i\n", x, y, width, height);

            fill(
                x * CELL_SIZE, 
                y * CELL_SIZE, 
                width * CELL_SIZE, 
                height * CELL_SIZE, 
                mat
            ); 
            n++;

            for (int dy = 0; dy < height; dy++) {
                for (int dx = 0; dx < width; dx++) {
                    Cell *cell = &CELL(x + dx, y + dy);
                    set_prev(cell, get_mat(*cell));
                }
            }

            x += width - 1;
        }
    }

    // int remaining = 0;

    // for (int y = 0; y < SIM_HEIGHT; y++) {
    //     for (int x = 0; x < SIM_WIDTH; x++) {
    //         if (is_dirty(CELL(x, y)))
    //             remaining++;
    //     }
    // }

    // printf("Remaining dirty cells: %d\n", remaining);

    return n;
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
        for (int j = y; j < y + height; j++)
            for (int i = x; i < x + width; i++)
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
