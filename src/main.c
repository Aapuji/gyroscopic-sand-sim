#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "sim.h"
#include "render.h"

int main(void) {
    srand(time(NULL));

    lcd_create();

    Sim sim;
    sim_create(&sim);

    put_sand_circle(&sim, SIM_WIDTH / 2, SIM_HEIGHT / 2, SIM_WIDTH / 4);
    // for (int i = -1; i <= 1; i++) {
    //     for (int j = -1; j <= 1; j++) {
    //         if (i == 0 && j == 0) {
    //             continue;
    //         }
    //         put_sand(&sim, SIM_WIDTH/2 + i, SIM_HEIGHT/2 + j);
    //     }
    // }
    const int n_start = mesh_sim(&sim, fill_rect);

    if (save_lcd_bmp("out/sim-start-debug.bmp") != 0) {
        fprintf(stderr, "Make sure you have an out/ directory,");
        perror("out/sim-start-debug.bmp");
        return 1;
    }

    unpause(&sim);
    unsigned int dir = UP - 3;
    for (int i = 0; i < 600; i++) {
        update(&sim, dir);
        if (i == 300) {
            dir = DOWN_LEFT + 1;
        }
        if (i % 20 == 0) {
            char name_buf[64] = {0};
            printf("ITER @%i: Quads generated: %i\n", i, mesh_sim(&sim, fill_rect));
            sprintf(name_buf, "out/sim-step-debug-%i.bmp", i);

            // save_sim_bmp(name_buf, &sim);
            save_lcd_bmp(name_buf);
        }
    }
    pause(&sim);
    
    printf("Done!\nQuads @ Start: %d\n", n_start);
    return 0;
}
