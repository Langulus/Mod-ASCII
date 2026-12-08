# Mod-ASCII
A Langulus plugin for rendering ASCII graphics

## Castle demo

Run `LangulusModASCIIDemo` from the build's `bin` directory so it can find the
modules and `data/assets/meshes/castle.obj`. Use the mouse to look around,
W/S to move forward or backward along the view, A/D to strafe, Space to go up,
and Left Ctrl to go down. Startup and shutdown
diagnostics are written to `ascii-demo.htm` in the same directory.

After the depth-tested scene is drawn, the renderer adds glyphs at depth
breaks and sharp folds where the surrounding RGB colors are similar. The
palette includes straight and diagonal lines, inside and outside corners,
half-line endpoints, T-junctions, and crossings. Flat surfaces and edges
already visible through color stay unmarked.

Silhouettes favor a single contour rather than repeated strokes across the
same depth transition. With a perspective camera, distant strokes blend
toward the surface color without changing the surface itself.

Long sloped depth edges use offset scanlines (`‾⎺⎻-⎼⎽_`), side bars
(`⎸|⎹`), and intermediate diagonals (`⟋⟍`) to show where the edge crosses
each terminal cell. The exact appearance depends on the terminal font.
