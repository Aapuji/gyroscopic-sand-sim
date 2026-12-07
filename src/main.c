#include <stdio.h>

#include "sim.h"

int main(void) {
    Sim sim;
    sim_create(&sim);
    put_batch_sand(&sim, 0, 100, 5, 20);

    printf("Started sim.\n");
    save_sim_bmp("out/sim-start-debug.bmp", &sim);
    step(&sim);
    save_sim_bmp("out/sim-step-debug.bmp", &sim);
    printf("Finished sim.\n");

}
