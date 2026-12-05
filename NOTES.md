# Notes

## Getting Library
## Testing LCD Monitor
We initially did some testing of the LCD monitor by trying to draw a checkerboard pattenrn by drawing individual pixels. However, it was very slow, which was very concerning.

However, once we got the example `graphicstest` working, we saw that it rendered very quickly, and realized it had `fillRect` and other batch rendering operations. So we realized that an irregular shape / a lot of deadspace is bad, with something like a checkerboard actually being the worst case. 

So it brings hope, but also our thoughts are that we should try to figure a way to draw the sim using as many rectangular regions as possible, for example maybe using Greedy Meshing.
