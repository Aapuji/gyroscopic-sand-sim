#include "render.h"
#include "sim.h"
#include <string.h>
#include <stdlib.h>
#include <Arduino.h>

void frame(Sim *sim, unsigned int dir, int speed) {
    for (int i = 0; i < speed; i++)
        update(sim, dir);
}

// The single-sided size of the square matrix used for the dilation and erosion
int structured_element_size = 3;

void morph_close(Sim *sim) {
    unsigned char last_col_vals[SIM_WIDTH] = {0};
    for (int y = 0; y < SIM_HEIGHT; y++) {
        unsigned char last_row_vals = 0;
        for (int x = 0; x < SIM_WIDTH; x++) {
            Cell *cell = &CELL(x, y);
            if (is_mat(*cell, SAND)) {
                for (int valley_size = structured_element_size - 1; valley_size > 0; valley_size--) {
                    // Check if there are `valley_size` number of previous empty holes

                    if (last_row_vals == 1 << valley_size) { // HORIZONTAL CHECK
                        for (int valley_index = 1; valley_index <= valley_size; valley_index++) {
                            set_morph(&CELL(x - valley_index, y), 1);
                        }
                        break;
                    }

                    if (last_row_vals == 1 << valley_size) { // VERTICAL CHECK
                        for (int valley_index = 1; valley_index <= valley_size; valley_index++) {
                            set_morph(&CELL(x, y - valley_index), 1);
                        }
                        break;
                    }
                }
                set_morph(cell, 1);
                last_row_vals = 0b1;
                last_col_vals[x] = 0b1;
            } else {
                set_morph(cell, 0);
                last_row_vals <<= 1;
                last_col_vals[x] <<=1;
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
    // int morph_start = millis();
    morph_close(sim);
    // Serial.println(millis() - morph_start);
    return greedy_mesh(sim, fill);
}
