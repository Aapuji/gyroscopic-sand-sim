#include "render.h"
#include "sim.h"

// #ifdef NDEBUG
    #include <stdio.h>
// #endif

/** All morphological closing arrays. 
 * They consist of
 *   - D0: Horizontal dilation of currently loaded row.
 *   - D1: Horizontal dilation of previous row.
 *   - D2: Horizontal dilation of second previous row.
 *   - E1: Horizontal erosion of previous row.
 *   - E2: Horizontal erosion of second previous row.
 *   - E3: Horizontal erosion of third previous row.
 * 
 * The pipeline is that a new row is loaded and horizontally dilated into D0. The current D0 is pushed to D1, D1 to D2, D2 popped.
 * Then D0, D1, and D2 are vertically dilated together and horizontally eroded as it is streamed to E1, pushing current E1 to E2, and E2 to E3, popping E3. 
 * Then E1, E2, E3 are vertically eroded together and streamed back into cell data.
 */
static uint32_t morph[6][MORPH_W] = {0};

void rot_ptr(uint32_t **a, uint32_t **b, uint32_t **c) {
    uint32_t *tmp = *a;
    *a = *b;
    *b = *c;
    *c = tmp;
}

void morph_close(Sim *sim) {
    // arrays for dilation
    uint32_t *D0 = morph[0];
    uint32_t *D1 = morph[1];
    uint32_t *D2 = morph[2];

    // arrays for erosion
    uint32_t *E1 = morph[3];
    uint32_t *E2 = morph[4];
    uint32_t *E3 = morph[5];

    for (int i = 0; i < MORPH_W; i++) {
        D0[i] = DILATION_BORD;
        D1[i] = DILATION_BORD;
        D2[i] = DILATION_BORD;
        E1[i] = EROSION_BORD;
        E2[i] = EROSION_BORD;
        E3[i] = EROSION_BORD;
    }

    // loads row of cells, and performs horizontal dilation
    // horizontal dilation of R[t] = R[t - 1] | R[t] | R[t + 1] 
    for (int y = 0; y < SIM_HEIGHT + 2; y++) {        
        for (int i = 0; i < MORPH_W; i++) {
            for (int j = 0; j < 32; j++) {
                int x = i * 32 + j;
                D0[i] |= (unsigned int) get_mat(EPHCELL(x, y)) << (31 - j);

                if (i > 0 && j == 0) {
                    D0[i - 1] |= (unsigned int) get_mat(EPHCELL(x, y));
                }
            }

            D0[i] |= D0[i] << 1 | D0[i] >> 1;

            // border bits should OR with neighboring elements
            if (i > 0) {
                D0[i - 1] |= D0[i]     >> 31;
                D0[i]     |= D0[i - 1] << 31;
            }
        }

        if (y > 0) {
            // performs vertical dilation, then horizontal erosion
            // vertical dilation of  C[t] = C[t - 1] | C[t] | C[t + 1]
            // horizontal erosion of R[t] = R[t - 1] & R[t] & R[t + 1]
            for (int i = 0; i < MORPH_W; i++) {
                E1[i] = D0[i] | D1[i] | D2[i];

                // border bits should AND with neighboring elements
                if (i > 0) {
                    E1[i - 1] &= 0xFFFFFFFEu | E1[i]     >> 31;
                    E1[i]     &= 0x7FFFFFFFu | E1[i - 1] << 31;
                }
            }

            // performs vertical erosion
            // vertical erosion of C[t] = C[t - 1] & C[t] & C[t + 1] 
            if (y > 1) {
                for (int i = 0; i < MORPH_W; i++) {
                    uint32_t word = E1[i] & E2[i] & E3[i];
                    for (int j = 0; j < 32; j++) {
                        int shift = 31 - j;
                        set_prev(&CELL(i * 32 + j, y), (word >> shift) & 0x1u);
                    }
                }
            }

            rot_ptr(&E3, &E2, &E1);

            for (int i = 0; i < MORPH_W; i++)
                E1[i] = EROSION_BORD;
        }

        rot_ptr(&D2, &D1, &D0);
        for (int i = 0; i < MORPH_W; i++)
            D0[i] = DILATION_BORD;
    }
}

// int should_grow_quad(Sim *sim, Material quad_mat, int x, int y) {
//     Cell cell = CELL(x, y);
//     int cell_and_quad_are_same = is_mat(cell, quad_mat);
//     switch (quad_mat) {
//         case EMPTY:
//             return cell_and_quad_are_same;
//         case SAND:
//             if (cell_and_quad_are_same)
//                 return 1;

//             unsigned int nearby_material_sum = 0u;
//             for (int dx = -1; dx <= 1; dx++) {
//                 for (int dy = -1; dy <= 1; dy++) {
//                     if (dx == 0 && dy == 0)
//                         continue;
                    
//                     nearby_material_sum += (unsigned int) get_mat(EPHCELL(x + dx, y + dy));
//                 }
//             }
//             // printf("X: %i, Y: %i: count: %i\n", x, y, nearby_material_sum);

//             return nearby_material_sum >= GREEDY_NEIGHBOR_THRESHOLD;
//     }
// }

int check_neighbors(Sim *sim, int x, int y) {
    int n = 0;
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int nx = CLAMP(x + dx, 0, SIM_WMAX);
            int ny = CLAMP(y + dy, 0, SIM_HMAX);

            // same cell, not the surrounding ones
            if (&CELL(nx, ny) == &CELL(x, y))
                continue;
            
            n += is_mat(CELL(nx, ny), SAND);
        }
    }

    return n >= GREEDY_NEIGHBOR_THRESHOLD;
}

// Returns what should be shown for the cell at given coordinates.
Material should_show(Sim *sim, int x, int y) {
    // Cell cell = CELL(x, y);
    
    // if (is_mat(cell, SAND))
    //     return SAND;

    // if (get_prev(cell) == SAND && check_neighbors(sim, x, y))
    //     return SAND;

    // return EMPTY;
    return get_prev(CELL(x, y));
}

int is_dirty(Sim *sim, int x, int y) {
    return should_show(sim, x, y) != get_prev(CELL(x, y));
}

// Checks if sand is within `K` cells in all four cardinal directions.
int sand_within(Sim *sim, int x, int y, int dx, int dy) {
    for (int i = 1; i <= COVER_DIST; i++) {
        int nx = x + i * dx;
        int ny = y + i * dy;

        if (nx < 0 || nx >= SIM_WIDTH || ny < 0 || ny >= SIM_HEIGHT)
            return 1;
        
        if (is_mat(CELL(nx, ny), SAND))
            return 1;
    }

    return 0;
}

int is_coverable(Sim *sim, int x, int y) {
    return is_mat(CELL(x, y), SAND)
        || sand_within(sim, x, y, -1, 0) && sand_within(sim, x, y, 1, 0)
        && sand_within(sim, x, y, 0, -1) && sand_within(sim, x, y, 0, 1);
}

int cover_pass(Sim *sim, void (*fill)(int x, int y, int width, int height, Material mat)) {
    int n = 0;
    for (int y = 0; y < SIM_HEIGHT; y++) {
        for (int x = 0; x < SIM_WIDTH; x++) {
            Cell cell = CELL(x, y);
            if (!is_mat(cell, SAND) || get_prev(cell) == SAND)
                continue;
            
            int width = 1;
            while (x + width < SIM_WIDTH && is_coverable(sim, x + width, y))
                width++;
            
            int height = 1;
            for (; y + height < SIM_HEIGHT; height++) {
                int k = 0;
                while (k < width && is_coverable(sim, x + k, y + height))
                    k++;
                
                if (k != width)
                    break;
            }

            int dirty = 0;
            int holes = 0;
            for (int dy = 0; dy < height; dy++) {
                for (int dx = 0; dx < width; dx++) {
                    Cell cur = CELL(x + dx, y + dy);
                    dirty += (get_prev(cur) != SAND);
                    holes += !is_mat(cur, SAND);
                }
            }

            if (width * height      >= MIN_COVER_AREA &&
                dirty * DIRTY_RATIO >= width * height &&
                holes * HOLE_RATIO  <= width * height
            ) {
                fill(
                    x * CELL_SIZE,
                    y * CELL_SIZE,
                    width * CELL_SIZE,
                    height * CELL_SIZE,
                    SAND
                );
                n++;

                for (int dy = 0; dy < height; dy++)
                    for (int dx = 0; dx < width; dx++)
                        set_prev(&CELL(x + dx, y + dy), SAND);
            }

            x += width - 1;
        }
    }
}

// Idea is: 
//   step() sets PREV bit to be material of it before the step. 
//   If that value is different from current material, then the cell is "dirty." 
//   If the cell is dirty, then we want to draw it. So instead of only creating mesh for cells that are SAND, we take for those that are dirty.
//   After updating the cell, we set it to being clean. This means it will be skipped over.

/** Meshes the given simulation directly using the callback.
 * 
 * The PREV bit of each cell is used and is set in this function. From this bit and the MAT bit, if the cell is dirty or not will be determined. 
 * 
 * 
 */ 
int greedy_mesh(Sim *sim, void (*fill)(int x, int y, int width, int height, Material mat)) {    
    int n = 0;

    fill(0, 0, BASE_WIDTH, BASE_HEIGHT, EMPTY);
    
    for (int y = 0; y < SIM_HEIGHT; y++) {
        for (int x = 0; x < SIM_WIDTH; x++) {
            if (get_prev(CELL(x, y)) == EMPTY)
                continue;

            const Material mat = get_mat(CELL(x, y));
            
            int width = 1;
            while(x + width < SIM_WIDTH && should_show(sim, x + width, y) == mat)
                width++;

            int height = 1;
            for (; y + height < SIM_HEIGHT; height++) {                
                int k = 0;
                while (k < width && should_show(sim, x + k, y + height) == mat)
                    k++;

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

            // for (int dy = 0; dy < height; dy++) {
            //     for (int dx = 0; dx < width; dx++) {
            //         set_prev(&CELL(x + dx, y + dy), mat);
            //     }
            // }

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

int mesh_sim(Sim *sim, void (*fill)(int x, int y, int width, int height, Material mat)) {
    // cover_pass(sim, fill);
    morph_close(sim);
    greedy_mesh(sim, fill);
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
