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
    const int n_start = mesh_sim(&sim, fill_rect);


    if (save_lcd_bmp("out/sim-start-debug.bmp") != 0) {
        fprintf(stderr, "Make sure you have an out/ directory,");
        perror("out/sim-start-debug.bmp");
        return 1;
    }

    unpause(&sim);
    for (int i = 0; i < 500; i++)
        update(&sim, UP - 3);
    pause(&sim);
    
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
