#include "render.h"
#include "sim.h"
#include <string.h>
#include <stdlib.h>
#include <Arduino.h>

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

int clamp_x_to_sim(int x) {
    return x > 0 ? (x < SIM_WIDTH ? x : SIM_WIDTH - 1) : 0;
}

int clamp_y_to_sim(int y) {
    return y > 0 ? (y < SIM_HEIGHT ? y : SIM_HEIGHT - 1) : 0;
}

// Only need a single bit per cell, just use bit packing
unsigned int dilated_buf[SIM_HEIGHT][4];

void set_dilated_buf(int x, int y, char val) {
    char int_to_pack_into = x / 32;
    char bit_index_of_target = 31 - x % 32;
    dilated_buf[y][int_to_pack_into] &= ~(1 << bit_index_of_target);
    dilated_buf[y][int_to_pack_into] |= (val == 1) << bit_index_of_target;
}

char get_dilated_buf(int x, int y) {
    char int_to_pack_into = x / 32;
    char bit_index_of_target = 31 - x % 32;
    return (dilated_buf[y][int_to_pack_into] & (1 << bit_index_of_target)) != 0;
}

void morph_close(Sim *sim) {
    for (int y = 0; y < SIM_HEIGHT; y++) {
        for (int x = 0; x < SIM_WIDTH; x++) {
            Cell *cell = &CELL(x, y);
            if (is_mat(*cell, EMPTY)) {
                set_dilated_buf(x, y, 0);
                set_morph(cell, 0);
                continue;
            }

            for (int i = -1; i <= 1; i++) {
                for (int j = -1; j <= 1; j++) {
                    int offset_x = clamp_x_to_sim(x + i);
                    int offset_y = clamp_y_to_sim(y + j);
                    set_dilated_buf(offset_x, offset_y, 1);
                    set_morph(&CELL(offset_x, clamp_y_to_sim(y + j)), 1);
                }
            }
        }
    }

    /* for (int i = 0; i < SIM_HEIGHT; i++) {
        for (int j = 0; j < SIM_WIDTH; j++) {
            Serial.print((int)get_dilated_buf(j, i));
        }
        Serial.println("");
    } */

    /* for (int y = 0; y < SIM_HEIGHT; y++) {
        for (int x = 0; x < SIM_WIDTH; x++) {
            Serial.print(get_dilated_buf(x, y) ? (is_mat(CELL(x, y), SAND) ? "2 " : "1 "): "  ");
        }
        Serial.println("");
    } */

    for (int y = 0; y < SIM_HEIGHT; y++) {
        for (int x = 0; x < SIM_WIDTH; x++) {
            Cell *cell = &CELL(x, y);
            if (get_morph(*cell) == 0) {
                set_morph(cell, 0);
                continue;
            }

            for (int i = -1; i <= 1; i++) {
                for (int j = -1; j <= 1; j++) {
                    int offset_x = clamp_x_to_sim(x + i);
                    int offset_y = clamp_y_to_sim(y + j);
                    if (get_dilated_buf(offset_x, offset_y) == 0) {
                        set_dilated_buf(offset_x, offset_y, 0);
                        set_morph(cell, 0);
                        break;
                    }
                }
            }
        }
    }

}

// Returns 1 if the cell should be assimilated into the current quad, or 0 otherwise.
int add_cell_to_mesh(Cell cell, Material current_quad_mat) {
    return ((Material) get_morph(cell) == current_quad_mat) && is_dirty(cell);
}

// Idea is: 
//   If that value is different from current material, then the cell is "dirty." 
//   If the cell is dirty, then we want to draw it. So instead of only creating mesh for cells that are SAND, we take for those that are dirty.
//   After updating the cell, we set it to being clean. This means it will be skipped over.

int greedy_mesh(Sim *sim, void (*fill)(int x, int y, int width, int height, Material mat)) {    
    int num_quads = 0;
    for (int y_cell = 0; y_cell < SIM_HEIGHT; y_cell++) {
        for (int x_cell = 0; x_cell < SIM_WIDTH; x_cell++) {
            if (!is_dirty(CELL(x_cell, y_cell))) {
                continue;
            }

            Material current_quad_mat = (Material) get_morph(CELL(x_cell, y_cell));
            int quad_length = 1;
            for (; quad_length < SIM_WIDTH - x_cell; quad_length++) {
                Cell cur_cell = CELL(x_cell + quad_length, y_cell);
                if (!add_cell_to_mesh(cur_cell, current_quad_mat)) {
                    break;
                }
            }

            int quad_height = 1;
            int done = 0;
            for (; quad_height < SIM_HEIGHT - y_cell; quad_height++) {
                for (int row_scan = 0; row_scan < quad_length; row_scan++) {
                    Cell cur_cell = CELL(x_cell + row_scan, y_cell + quad_height);
                    if (!add_cell_to_mesh(cur_cell, current_quad_mat)) {
                        done = 1;
                        break;
                    }
                }
                if (done) {
                    break;
                }
            }


            num_quads++;

            for (int i = 0; i < quad_length; i++) {
                for (int j = 0; j < quad_height; j++) {
                    Cell *current_cell = &CELL(x_cell + i, y_cell + j);
                    set_prev(current_cell, current_quad_mat);
                }
            }

            fill(x_cell, y_cell, quad_length, quad_height, current_quad_mat);
            x_cell += quad_length;
        }
    }

    return num_quads;
}

int mesh_sim(Sim *sim, void (*fill)(int x, int y, int width, int height, Material mat)) {
    int morph_start = millis();
    morph_close(sim);
    Serial.println(millis() - morph_start);
    return greedy_mesh(sim, fill);
}
