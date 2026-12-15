#include "render.h"
#include "sim.h"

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
