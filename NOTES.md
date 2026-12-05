# Notes

## Getting Library
## Testing LCD Monitor
We initially did some testing of the LCD monitor by trying to draw a checkerboard pattenrn by drawing individual pixels. However, it was very slow, which was very concerning.

However, once we got the example `graphicstest` working, we saw that it rendered very quickly, and realized it had `fillRect` and other batch rendering operations. So we realized that an irregular shape / a lot of deadspace is bad, with something like a checkerboard actually being the worst case. 

So it brings hope, but also our thoughts are that we should try to figure a way to draw the sim using as many rectangular regions as possible, for example maybe using Greedy Meshing. Also, our current thought is to have a grid of cells, and particles have to occupy an entire cell.

So we devised a test for the rendering rate:
 - Choose a particle size.
 - Render particles continuously to see what frame budget we can handle (hopefully at least 30fps). This would of course be the worst-case, as often many particles would be adjacent and thus be able to be meshed together.

For the simulation, our idea is that since we want the user to be able to rotate it, we have a direction of gravity that all sand particles gravitate towards, which can move based on the gyroscope's outputs, and then we treat the edges of the box as immovable sand particles, that way the cellular automaton logic for the cells should stay relatively simple (at least with regards to collision with the edges of the simulation).
