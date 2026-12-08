#include "sim.h"

#include <math.h>
#include <stdlib.h>


// #ifdef NDEBUG
    #include <stdio.h>
// #endif

// Cell

void sand(Cell *cell) {
    cell->raw |= SAND;
}

void empty(Cell *cell) {
    cell->raw &= ~MAT_MASK;
}

unsigned int get_mat(Cell cell) {
    return cell.raw & MAT_MASK;
}

int is_mat(Cell cell, Material mat) {
    return get_mat(cell) == mat;
}

void set_mat(Cell *dest, Cell src) {
    empty(dest);
    dest->raw |= get_mat(src);
}

unsigned int get_seen(Cell cell) {
    return (cell.raw & SEEN_MASK) >> SEEN_SHIFT;
}

// `unseen` should be unshifted mask of seen bit.
int is_seen(Cell cell, int unseen) {
    return get_seen(cell) != unseen;
}

void flip_seen(Cell *cell) {
    cell->raw ^= SEEN_MASK;
}

unsigned int get_dir(Cell cell) {
    return (cell.raw & DIR_MASK) >> DIR_SHIFT;
}

void clear_dir(Cell *cell) {
    cell->raw &= ~DIR_MASK;
}

void set_dir(Cell *cell, unsigned int dir) {
    clear_dir(cell);
    cell->raw |= dir << DIR_SHIFT;
}

unsigned int dir_min(unsigned int dir) {
    return dir - DIR_REL_MIN;
}

unsigned int dir_max(unsigned int dir) {
    return dir + DIR_REL_MAX;
}

Dir get_phys_dir(unsigned int dir) {
    return (dir + DIR_REL_MIN) / DIR_INC * DIR_INC & DIR_MOD;
}

void get_rel_coord(Dir phys_dir, int *dx, int *dy) {
    switch (phys_dir) {
        case DOWN:
            *dx = 0;
            *dy = 1;
            break;
        case DOWN_RIGHT:
            *dx = 1;
            *dy = 1;
            break;
        case RIGHT:
            *dx = 1;
            *dy = 0;
            break;
        case UP_RIGHT:
            *dx = 1;
            *dy = -1;
            break;
        case UP:
            *dx = 0;
            *dy = -1;
            break;
        case UP_LEFT:
            *dx = -1;
            *dy = -1;
            break;
        case LEFT:
            *dx = -1;
            *dy = 0;
            break;
        case DOWN_LEFT:
            *dx = -1;
            *dy = 1;
            break;
    }
}

void move_cell(Cell *to, Cell *from) {
    set_mat(to, *from);
    set_dir(to, get_dir(*from));
    empty(from);
    clear_dir(from);
}

// RingBuffer

void buffer_create(RingBuffer *buf) {
    buf->write = 0;
    buf->read = 0;
    buf->count = 0;
}

int is_buffer_full(const RingBuffer *buf) {
    return buf->count == BUFFER_SIZE;
}

int is_buffer_empty(const RingBuffer *buf) {
    return buf->count == 0;
}

// Returns 0 if buffer if full, otherwises returns 1 upon successful push.
int push(RingBuffer *buf, Cell *cell) {
    if (is_buffer_full(buf))
        return 0;
    
    buf->buffer[buf->write] = cell;
    buf->write = (buf->write + 1) % BUFFER_SIZE;
    buf->count++;
    return 1;
}

// Returns 0 if buffer is empty, otherwise returns 1.
int pop(RingBuffer *buf, Cell **cell) {
    if (is_buffer_empty(buf))
        return 0;
    
    *cell = buf->buffer[buf->read];
    buf->read = (buf->read + 1) % BUFFER_SIZE;
    buf->count--;
    return 1;
}

// Sim

void sim_create(Sim *sim) {
    sim->state = PAUSED;
    buffer_create(&sim->bfs_queue);
    clear(sim);
}

int sim_size(Sim *sim) {
    return SIM_HEIGHT * SIM_WIDTH;
}

void clear(Sim *sim) {
    for (int y = 0; y < SIM_HEIGHT; y++)
        for (int x = 0; x < SIM_WIDTH; x++)
            CELL(x, y).raw = 0u;
}

void pause(Sim *sim) {
    sim->state = PAUSED;
}

void unpause(Sim *sim) {
    sim->state = RUNNING;
}

void put_sand(Sim *sim, int x, int y) {
    if (x < 0 || x >= SIM_WIDTH || y < 0 || y >= SIM_HEIGHT)
        return;

    sand(&CELL(x, y));
}

void put_sand_batch(Sim *sim, int sx, int ex, int sy, int ey) {
    for (int x = sx; x < ex; x++)
        for (int y = sy; y < ey; y++)
            put_sand(sim, x, y);
}

void put_sand_circle(Sim *sim, int x, int y, int r) {
    for (int i = y - r; i <= y + r; i++) {
        const float dy = i - y;
        const float dx = sqrtf(r*r - dy*dy);
        const int left = (int) ceilf(x - dx);
        const int right = (int) floorf(x + dx);
        put_sand_batch(sim, left, right, i, i+1);
    }
}

// Does an update for a single cell
void step(Sim *sim, int x, int y, unsigned int dir) {   
    if (x < 0 || x >= SIM_WIDTH ||
        y < 0 || y >= SIM_HEIGHT)
        return;
    
    const Cell cell = CELL(x, y);
    unsigned int acc = (get_dir(cell) + dir) & DIR_MOD;

    switch (get_mat(cell)) {
        case EMPTY: break;
        case SAND: {
            int dx, dy;
            const Dir phy_dir = get_phys_dir(acc);
            const int sign = (rand() % 2) * 2 - 1;

            // TODO: Randomize L and R order?
            // Move D
            if (get_rel_coord(phy_dir, &dx, &dy), is_mat(PHCELL(x + dx, y + dy), EMPTY)) {
                set_dir(&CELL(x, y), acc - phy_dir);
                move_cell(&CELL(x + dx, y + dy), &CELL(x, y));
            // Move R
            } else if (get_rel_coord(phy_dir + sign * DIR_INC & DIR_MOD, &dx, &dy), is_mat(PHCELL(x + dx, y + dy), EMPTY)) {
                set_dir(&CELL(x, y), acc - phy_dir);
                move_cell(&CELL(x + dx, y + dy), &CELL(x, y));
            // Move L
            } else if (get_rel_coord(phy_dir - sign * DIR_INC & DIR_MOD, &dx, &dy), is_mat(PHCELL(x + dx, y + dy), EMPTY)) {
                set_dir(&CELL(x, y), acc - phy_dir);
                move_cell(&CELL(x + dx, y + dy), &CELL(x, y));
            }
        }
    }
}

void indices_of(Sim *sim, const Cell *cell, int *x, int *y) {
    int i = (int) ((const char *) cell - (const char *) sim->cells) / sizeof(Cell);
    *y = i / SIM_WIDTH;
    *x = i % SIM_WIDTH;
}

// Size = 4
void shuffle(int *arr) {
    for (int i = 3; i > 0; i--) {
        int k = rand() % (i + 1);
        int tmp = arr[i];
        arr[i] = arr[k];
        arr[k] = tmp;
    }
}

void push_new_neighbors(Sim *sim, const Cell *cell, int unseen) {
    int x, y;
    indices_of(sim, cell, &x, &y);

    static const int dx[] = {0, 0, -1, 1};
    static const int dy[] = {-1, 1, 0, 0};
    int is[] = {0, 1, 2, 3};
    shuffle(is);

    for (int j = 0; j < 4; j++) {
        const int i = is[j];
        int nx = x + dx[i];
        int ny = y + dy[i];

        if (nx < 0 || nx >= SIM_WIDTH ||
            ny < 0 || ny >= SIM_HEIGHT)
            continue;
        
        Cell *neighbor = &CELL(nx, ny);

        if (get_seen(*neighbor) == unseen) {
            flip_seen(neighbor);

            if (!push(&sim->bfs_queue, neighbor)) {
                fprintf(stderr, "Queue overflow: (x, y) = (%d, %d)", nx, ny);
                exit(1);
            }
        }
    }
}

void get_root(unsigned int dir, int *x, int *y) {
    // Down - a middle cell on bottom border
    if (dir == DOWN) {
        int xvals[2] = {SIM_WIDTH / 2 - 1, SIM_WIDTH / 2};
        *x = xvals[rand() % 2];
        *y = SIM_HMAX;
    // Down Right - bottom right corner
    } else if (dir < RIGHT) {
        *x = SIM_WMAX;
        *y = SIM_HMAX;
    // Right - a middle cell on right border
    } else if (dir == RIGHT) {
        int yvals[2] = {SIM_HEIGHT / 2 - 1, SIM_HEIGHT / 2};
        *x = SIM_WMAX;
        *y = yvals[rand() % 2];
    // Up Right - top right corner
    } else if (dir < UP) {
        *x = SIM_WMAX;
        *y = 0;
    // Up - middle cell on top border
    } else if (dir == UP) {
        int xvals[2] = {SIM_WIDTH / 2 - 1, SIM_WIDTH / 2};
        *x = xvals[rand() % 2];
        *y = 0;
    // Up Left - top left corner
    } else if (dir < LEFT) {
        *x = 0;
        *y = 0;
    // Left - a middle cell on left border
    } else if (dir == LEFT) {
        int yvals[2] = {SIM_HEIGHT / 2 - 1, SIM_HEIGHT / 2};
        *x = 0;
        *y = yvals[rand() % 2];
    // Down Left - bottom left corner
    } else {
        *x = 0;
        *y = SIM_HMAX;
    }
}

// Direction is a 6-bit integer. Down is 0, moving by 1/64 of a rotation each until a nearly full rotation at 63.
void update(Sim *sim, unsigned int dir) {
    if (sim->state != RUNNING)
        return;
    
    if (!is_buffer_empty(&sim->bfs_queue)) {
        fprintf(stderr, "Some error occured\n");
        return;
    }

    int rx, ry;
    get_root(dir, &rx, &ry);
    Cell *root = &CELL(rx, ry);
    
    int unseen = get_seen(*root);
    push(&sim->bfs_queue, root);
    flip_seen(root);

    while (!is_buffer_empty(&sim->bfs_queue)) {
        Cell *cell;
        int x, y;

        pop(&sim->bfs_queue, &cell);
        push_new_neighbors(sim, cell, unseen);
        indices_of(sim, cell, &x, &y);
        step(sim, x, y, dir);
    }
}

int run(Sim *sim) {
    // TODO: impl this
}

// #ifdef NDEBUG
    // For visualization. Writes to a BMP file, because that's really easy and cross-platform and I can't be bothered with something more complex for what's really just a test.
    typedef struct {
        uint8_t r, g, b;
    } Color;

    static Color cell_color(Cell cell) {
        switch (get_mat(cell) & MAT_MASK) {
            case EMPTY: return (Color) { 0, 0, 0 };
            case SAND: return (Color) { 255, 255, 0 };
            default: return (Color) { 255, 0, 255 };
        }
    }

    // NOTE: If we change the width, we may have to add some padding, as BMP files need each row to be 4-byte aligned.
    int save_sim_bmp(const char *path, Sim *sim) {
        FILE *file = fopen(path, "wb");
        if (!file)
            return -1;
        
        // Header
        #pragma pack(push, 1)
        typedef struct {
            const uint32_t bc_size;
            const uint16_t bc_width;
            const uint16_t bc_height;
            const uint16_t bc_planes;
            const uint16_t bc_bit_count;
        } BitmapCoreHeader;

        typedef struct {
            const uint8_t bf_type0;
            const uint8_t bf_type1;
            const uint32_t bf_size;
            const uint16_t bf_res1;
            const uint16_t bf_res2;
            const uint32_t bf_off_bits;
        } BitmapFileHeader;
        #pragma pack(pop)

        const uint32_t size = 26 + BASE_HEIGHT * BASE_WIDTH * 24;
        const BitmapFileHeader bmphead = {
            .bf_type0 = 'B',
            .bf_type1 = 'M',
            .bf_size = size,
            .bf_res1 = 0,
            .bf_res2 = 0,
            .bf_off_bits = 26
        };
        const BitmapCoreHeader dibhead = {
            .bc_size = 12,
            .bc_width = BASE_WIDTH,
            .bc_height = BASE_HEIGHT,
            .bc_planes = 1,
            .bc_bit_count = 24
        };
        fwrite((uint8_t *) &bmphead, 1, sizeof(BitmapFileHeader), file);
        fwrite((uint8_t *) &dibhead, 1, sizeof(BitmapCoreHeader), file);

        // Data (bottom to top)
        for (int y = SIM_HMAX; y >= 0; y--) {
            for (int ny = 0; ny < CELL_SIZE; ny++) {
                for (int x = 0; x < SIM_WIDTH; x++) {
                    Color color = cell_color(CELL(x, y));

                    for (int nx = 0; nx < CELL_SIZE; nx++) {
                        uint8_t bgr[] = {color.b, color.g, color.r}; // BMP has reversed color order
                        if (fwrite(bgr, sizeof(uint8_t), 3, file) != 3) {
                            fclose(file);
                            return -1;
                        }
                    }
                }
            }
        }

        int success = !ferror(file);
        if (fclose(file) != 0)
            success = 0;
        
        return success ? 0 : -1;
    }
// #endif

