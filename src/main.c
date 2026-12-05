#include <string.h>
#include "sim.h"
#include "grid_update.h"
#include "render.h"

void init_grid(grain grid[GRID_SIZE][GRID_SIZE]) {
  memset(grid, ' ', GRID_SIZE * GRID_SIZE);
  for (int y = 15; y < 20;) {
    for (int x = 10; x < 20; x++) {
      grid[y][x] = 'x';
    }
  }
}

int main(void) {
  grain grid[GRID_SIZE][GRID_SIZE];

  while (1) {
      update(grid);
      render(grid);
  }

  return 0;
}
