#ifndef SIM_H
#define SIM_H

// #ifdef __cplusplus
// extern "C" {
// #endif

#include <stdint.h>
#include <stdio.h>

// Dimensions of underlying display (ie. maximum resolution)
#define BASE_WIDTH  320 
#define BASE_HEIGHT 480

// Dimensions and scaling of simulation
// From here, coordinates in the sim use the sim scale, not base scale
#define CELL_SIZE  3    // number of pixels per side, ideally should divide BASE_WIDTH and BASE_HEIGHT
#define SIM_WIDTH  (BASE_WIDTH / CELL_SIZE)
#define SIM_HEIGHT (BASE_HEIGHT / CELL_SIZE)
#define SIM_WMAX   (SIM_WIDTH - 1)
#define SIM_HMAX   (SIM_HEIGHT - 1)

#define MIN(A, B) (((A) < (B)) ? (A) : (B))
#define MAX(A, B) (((A) < (B)) ? (B) : (A))

typedef enum {
    PAUSED,
    RUNNING
} SimState;

/** Represents the state of a single cell.
 * 
 *  Bit Layout (MSB to LSB):
 * ```
 * +-------+-------+-------+-------+-------+-------+-------+-------+
 * |   7   |   6   |   5   |   4   |   3   |   2   |   1   |   0   |
 * +-------+-------+-------+-------+-------+-------+-------+-------+
 * |               DIRECTION               | MORPH | PREV  |  MAT  |
 * +-------+---------------+-------+-------------------------------+
 * ```
 * - Bits 7:3 are the direction accumulation that the particle experiences
 * - Bit 2 is the morph bit, which is used and set by the morphological closing algorithm in the renderer
 * - Bit 1 is the material rendered at that cell in the previous frame
 * - Bit 0 is the material, which is either 0 (empty) or 1 (sand)  
*/
typedef struct {
    uint8_t raw;
} Cell;

#define MAT_MASK    0x1u     // Mask to get bit 0
#define PREV_MASK   0x2u     // Mask to get bit 1
#define PREV_SHIFT  1
#define MORPH_MASK  0x4u
#define MORPH_SHIFT 2
#define DIR_MASK    0xF8u    // Mask to get bits 3-7
#define DIR_SHIFT   3

typedef enum {
    EMPTY = 0,
    SAND
} Material;

// This is not the valid values of a direction (which are instead a 6-bit unsigned int), but rather the physical directions.
typedef enum {
    DOWN       = 0u,
    DOWN_RIGHT = 4u,
    RIGHT      = 8u,
    UP_RIGHT   = 12u,
    UP         = 16u,
    UP_LEFT    = 20u,
    LEFT       = 24u,
    DOWN_LEFT  = 28u
} Dir;

#define NUM_DIRS    32
#define DIR_INC     4u
#define DIR_CARD    (2u * DIR_INC)
#define DIR_REL_MIN 2
#define DIR_REL_MAX 1
#define DIR_MOD     (DIR_MASK >> DIR_SHIFT)

typedef struct {
    SimState state;
    Cell cells[SIM_HEIGHT][SIM_WIDTH];
    unsigned char filled_cells_in_row[SIM_HEIGHT];
} Sim;

unsigned int get_mat(Cell cell);
int is_mat(Cell cell, Material mat);
unsigned int get_prev(Cell cell);
void set_prev(Cell *cell, unsigned int prev);
void flip_prev(Cell *cell);
int is_dirty(Cell cell);
unsigned int get_morph(Cell cell);
void set_morph(Cell *cell, unsigned int morph);

void sim_create(Sim *sim);
int sim_size(Sim *sim);
void clear(Sim *sim);
void pause(Sim *sim);
void unpause(Sim *sim);
void put_sand(Sim *sim, int x, int y);
void put_sand_batch(Sim *sim, int sx, int ex, int sy, int ey);
void put_sand_circle(Sim *sim, int x, int y, int r);
void update(Sim *sim, unsigned int dir);

unsigned int get_morph(Cell cell);
void set_morph(Cell *cell, unsigned int morph);

// Macro to easily get the cell at `(x, y)` in `sim`. Of course, it assumes `sim` is a pointer to a `Sim`. 
#define CELL(X, Y) sim->cells[Y][X]

// Macro to get cell or yield a phantom border cell.
// Not valid lvalue.
// Phantom cell will always be `SAND`. Thus if `PHCELL(x, y)` is `EMPTY` it must be a valid cell and thus can be a valid lvalue with `CELL(x, y)`.
#define PHCELL(X, Y) (                                      \
    (X) < 0 || (X) > SIM_WMAX || (Y) < 0 || (Y) > SIM_HMAX  \
        ? (Cell) { .raw=SAND }                              \
        : CELL(X, Y)                                        \
)

// #ifdef __cplusplus
// }
// #endif

#endif
