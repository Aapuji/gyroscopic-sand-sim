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

    // put_sand_circle(&sim, SIM_WIDTH / 2, SIM_HEIGHT / 2, SIM_WIDTH / 4);
    for (int i = -1; i <= 1; i++) {
        for (int j = -1; j <= 1; j++) {
            if (i == 0 && j == 0) {
                continue;
            }
            put_sand(&sim, SIM_WIDTH/2 + i, SIM_HEIGHT/2 + j);
        }
    }
    const int n_start = mesh_sim(&sim, fill_rect);


    if (save_lcd_bmp("out/sim-start-debug.bmp") != 0) {
        fprintf(stderr, "Make sure you have an out/ directory,");
        perror("out/sim-start-debug.bmp");
        return 1;
    }

    /* unpause(&sim);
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
    pause(&sim); */
    
    const int n_step = mesh_sim(&sim, fill_rect);

    if (save_sim_bmp("out/sim-step-debug.bmp", &sim) != 0) {
        perror("out/sim-step-debug.bmp");
        return 1;
    }

    unpause(&sim);
    for (int i = 0; i < 200; i++)
        update(&sim, DOWN_LEFT + 1);
    pause(&sim);

    const int n_step2 = mesh_sim(&sim, fill_rect);

    if (save_sim_bmp("out/sim-step2-debug.bmp", &sim) != 0) {
        perror("out/sim-step-debug.bmp");
        return 1;
    }

    printf("Done!\nQuads @ Start: %d\nQuads @ Step: %d\nQuads @ Step 2: %d", n_start, n_step, n_step2);
    return 0;
}
