#include "render.h"

void frame(Sim *sim, unsigned int dir, int speed) {
    for (int i = 0; i < speed; i++)
        update(sim, dir);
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

            const Material mat = (Material) get_mat(CELL(x, y));
            
            int i = 1;
            while (x + i < SIM_WIDTH) {
                Cell cell = CELL(x + i, y);

                if (get_mat(cell) != mat)
                    break;

                i++;
            }

            int j = 1;
            for (; y + j < SIM_HEIGHT; j++) {                
                int k = 0;
                for (; k < i; k++) {
                    const Cell cell = CELL(x + k, y + j);
                    if (get_mat(cell) != mat)
                        break;
                }

                if (k != i)
                    break;
            }

            fill(
                x * CELL_SIZE, 
                y * CELL_SIZE, 
                i * CELL_SIZE, 
                j * CELL_SIZE, 
                mat
            ); 
            n++;

            for (int dy = 0; dy < j; dy++) {
                for (int dx = 0; dx < i; dx++) {
                    set_prev(&CELL(x + dx, y + dy), mat);
                }
            }

            x += i - 1;
        }
    }

    int remaining = 0;

    for (int y = 0; y < SIM_HEIGHT; y++) {
        for (int x = 0; x < SIM_WIDTH; x++) {
            if (is_dirty(CELL(x, y)))
                remaining++;
        }
    }

    return n;
}

