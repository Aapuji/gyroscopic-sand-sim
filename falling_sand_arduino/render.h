#ifndef RENDER_H
#define RENDER_H

// #ifdef __cplusplus
// extern "C" {
// #endif

// The purpose of this file / part of program is to get, from the sim, what regions to fill.
// Then, we can write .ino code for actually interfacing with the device.
// Particularly, we will make use of Greedy Meshing.

#include "sim.h"

#define SPEED 1
#define DILATION_BORD 0u
#define EROSION_BORD  0xFFFFFFFFu
#define MORPH_W       ((SIM_WIDTH + 31) / 32) // ceil(SIM_WIDTH / 32)

typedef struct {
    int num_quads;
    int dirty_pixels;
    int clean_pixels;
} MeshStats;

// Takes in the `sim` and calls the given `fill_rect` function with the quad's position and dimensions.
// Returns number of calls to `fill_rect`.
int mesh_sim(Sim *sim, void (*fill)(int x, int y, int width, int height, Material mat));
void morph_close(Sim *sim);

// #ifdef NDEBUG
    typedef struct {
        uint8_t r, g, b;
    } Color;
    
    typedef struct {
        Color pixels[BASE_HEIGHT][BASE_WIDTH];
    } FakeLCD;

    void frame(Sim *sim, unsigned int dir, int speed);
    void lcd_create();
    void fill_rect(int x, int y, int width, int height, Material mat);
    int save_lcd_bmp(const char *path);
// #endif

// #ifdef __cplusplus
// }
// #endif

#endif
