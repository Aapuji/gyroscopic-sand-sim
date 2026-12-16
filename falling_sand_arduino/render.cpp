#include "render.h"
#include "sim.h"

void frame(Sim *sim, unsigned int dir, int speed) {
    for (int i = 0; i < speed; i++)
        update(sim, dir);
}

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
                if (y >= SIM_HEIGHT) {
                    D0[i] = DILATION_BORD;
                } else {
                    int x = i * 32 + j;
                    D0[i] |= (unsigned int) get_mat(CELL(x, y)) << (31 - j);

                    if (i > 0 && j == 0) {
                        D0[i - 1] |= (unsigned int) get_mat(CELL(x, y));
                    }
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

// Idea is: 
//   If that value is different from current material, then the cell is "dirty." 
//   If the cell is dirty, then we want to draw it. So instead of only creating mesh for cells that are SAND, we take for those that are dirty.
//   After updating the cell, we set it to being clean. This means it will be skipped over.

int greedy_mesh(Sim *sim, void (*fill)(int x, int y, int width, int height, Material mat)) {    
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

int mesh_sim(Sim *sim, void (*fill)(int x, int y, int width, int height, Material mat)) {
    morph_close(sim);
    return greedy_mesh(sim, fill);
}
