#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "sim.h"

int main(void) {
    srand(time(NULL));
    Sim sim;
    sim_create(&sim);

    // put_sand_batch(&sim, SIM_WIDTH / 4, 3 * SIM_WIDTH / 4, SIM_HEIGHT / 2, 3 * SIM_HEIGHT / 4);
    put_sand_circle(&sim, SIM_WIDTH / 2, SIM_HEIGHT / 2, SIM_WIDTH / 4);

    if (save_sim_bmp("out/sim-start-debug.bmp", &sim) != 0) {
        fprintf(stderr, "Make sure you have an out/ directory,");
        perror("out/sim-start-debug.bmp");
        return 1;
    }

    unpause(&sim);
    for (int i = 0; i < SIM_HEIGHT * 4; i++) {
        update(&sim, DOWN_RIGHT + 12);
    }
    pause(&sim);

    if (save_sim_bmp("out/sim-step-debug.bmp", &sim) != 0) {
        perror("out/sim-step-debug.bmp");
        return 1;
    }

    printf("Done!");
    return 0;
}
