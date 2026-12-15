#ifndef SIM_H
#define SIM_H

#include <stdint.h>

// Dimensions of underlying display (ie. maximum resolution)
#define BASE_WIDTH  320 
#define BASE_HEIGHT 480

// Dimensions and scaling of simulation
// From here, coordinates in the sim use the sim scale, not base scale
#define CELL_SIZE  2    // number of pixels per side, ideally should divide BASE_WIDTH and BASE_HEIGHT
#define SIM_WIDTH  (BASE_WIDTH / CELL_SIZE)
#define SIM_HEIGHT (BASE_HEIGHT / CELL_SIZE)
#define SIM_WMAX   (SIM_WIDTH - 1)
#define SIM_HMAX   (SIM_HEIGHT - 1)

#define MIN(A, B) (((A) < (B)) ? (A) : (B))
#define MAX(A, B) (((A) < (B)) ? (B) : (A))
#define CLAMP(X, LO, HI) MIN(MAX(X, LO), HI)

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
 * |                   DIRECTION                   | PREFM |  MAT  |
 * +-------+---------------+-------+-------------------------------+
 * ```
 * - Bits 7:2 are the direction accumulation that the particle experiences.
 * - Bit 1 is the material that was rendered in the previous frame. 
 *    - This may not necessarily be the previous material, because one frame may consist of many simulation updates.
 *    -  Also because the mesher may do some shenanigans to optimize meshing which may actually change what is rendered.
 * - Bit 0 is the material, which is either 0 (empty) or 1 (sand).
*/
typedef struct {
    uint8_t raw;
} Cell;

#define MAT_MASK   0x1u
#define PREV_MASK  0x2u
#define PREV_SHIFT 1
#define DIR_MASK   0xFCu
#define DIR_SHIFT  2

typedef enum {
    EMPTY = 0,
    SAND
} Material;

// This is not the valid values of a direction (which are instead a 6-bit unsigned int), but rather the physical directions.
typedef enum : unsigned int {
    DOWN       = 0u,
    DOWN_RIGHT = 8u,
    RIGHT      = 16u,
    UP_RIGHT   = 24u,
    UP         = 32u,
    UP_LEFT    = 40u,
    LEFT       = 48u,
    DOWN_LEFT  = 56u
} Dir;

#define DIR_INC     8u
#define DIR_CARD    (2u * DIR_INC)
#define DIR_REL_MIN 4
#define DIR_REL_MAX 3
#define DIR_MOD     (DIR_MASK >> DIR_SHIFT)

typedef struct {
    SimState state;
    Cell cells[SIM_HEIGHT][SIM_WIDTH];
} Sim;

Material get_mat(Cell cell);
int is_mat(Cell cell, Material mat);
void set_mat_value(Cell *cell, Material mat);
unsigned int get_prev(Cell cell);
void set_prev(Cell *cell, unsigned int prev);

void sim_create(Sim *sim);
int sim_size(Sim *sim);
void clear(Sim *sim);
void pause(Sim *sim);
void unpause(Sim *sim);
void put_sand(Sim *sim, int x, int y);
void put_sand_batch(Sim *sim, int sx, int ex, int sy, int ey);
void put_sand_circle(Sim *sim, int x, int y, int r);
void update(Sim *sim, unsigned int dir);

// Macro to easily get the cell at `(x, y)` in `sim`. Of course, it assumes `sim` is a pointer to a `Sim`. 
#define CELL(X, Y) sim->cells[Y][X]

// Macro to get cell or yield a phantom/phony border cell.
// Not valid lvalue.
// However, based on `MAT`, certain responses could mean that `CELL(X, Y)` is a valid lvalue.
#define PHCELL_MAT(X, Y, MAT) (                         \
    (X) < 0 || (X) > SIM_WMAX || (Y) < 0 || (Y) > SIM_HMAX  \
        ? (Cell) { .raw=MAT }                           \
        : CELL(X, Y)                                        \
)

// Macro to get cell or yield a phantom/phony border cell.
// Not valid lvalue.
// Phantom cell will always be `SAND`. Thus if `PHCELL(x, y)` is `EMPTY` it must be a valid cell and thus can be a valid lvalue with `CELL(x, y)`.
#define PHCELL(X, Y) PHCELL_MAT(X, Y, SAND)

// Macro to get cell or yield a phantom/phony border cell, with phony cell being EMPTY
// Not valid lvalue.
// Phantom cell will always be `EMPTY`.
#define EPHCELL(X, Y) PHCELL_MAT(X, Y, EMPTY)

// #ifdef NDEBUG
    // For visualization. Writes to a BMP file, because that's really easy and cross-platform and I can't be bothered with something more complex for what's really just a test.
    
    int save_sim_bmp(const char *path, Sim *sim);
// #endif

#endif
