#ifndef SIM_H
#define SIM_H

// Dimensions of underlying display (ie. maximum resolution)
#define BASE_WIDTH  320 
#define BASE_HEIGHT 480

// Dimensions and scaling of simulation
// From here, coordinates in the sim use the sim scale, not base scale
#define GRAIN_SIZE 2    // number of pixels per side, ideally should divide BASE_WIDTH and BASE_HEIGHT
#define SIM_WIDTH  (BASE_WIDTH / GRAIN_SIZE)
#define SIM_HEIGHT (BASE_HEIGHT / GRAIN_SIZE)
#define SIM_WMAX   (SIM_WIDTH - 1)
#define SIM_HMAX   (SIM_HEIGHT - 1)

typedef enum {
    PAUSED,
    RUNNING
} SimState;

// For now only holds two states, but likely we'll need to add some sort of direction (or velocity) vector so that it will be able to move towards a diagonal direction of gravitation
// Perhaps have a bit for the update "epoch".
typedef enum : unsigned char {
    EMPTY,
    SAND
} Cell;

// For now, we keep a vector of grains.
typedef struct {
    SimState state;
    Cell cells[SIM_HEIGHT][SIM_WIDTH];
} Sim;

void sim_create(Sim *sim);
int sim_size(Sim *sim);
void clear(Sim *sim);
void pause(Sim *sim);
void unpause(Sim *sim);
void put_sand(Sim *sim, int x, int y);
void put_batch_sand(Sim *sim, int sx, int ex, int sy, int ey);
void step(Sim *sim);
int run(Sim *sim);

// Macro to easily get the cell at `(x, y)` in `sim`. Of course, it assumes `sim` is a pointer to a `Sim`. 
#define CELL(X, Y) sim->cells[Y][X]

// #ifdef NDEBUG
    // For visualization. Writes to a BMP file, because that's really easy and cross-platform and I can't be bothered with something more complex for what's really just a test.
    
    int save_sim_bmp(const char *path, Sim *sim);
// #endif

#endif
