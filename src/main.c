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
    long long total = mesh_sim(&sim, fill_rect);
    int max = total;
    int count = 1;
    printf("ITER @0: Quads generated %lli\n", total);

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
            int n = mesh_sim(&sim, fill_rect);
            if (n > max)
                max = n;
            total += n;
            count++;
            printf("ITER @%i: Quads generated: %i\n", i, n);
            sprintf(name_buf, "out/sim-step-debug-%i.bmp", i);

            // save_sim_bmp(name_buf, &sim);
            save_lcd_bmp(name_buf);
        }
    }
    pause(&sim);

    printf("Done!\n== STATS ==\nMax Quads: %i\nAvg Quads: %.2f\nFrames: %i\n", max, (double) total / count, count);
    return 0;
}
