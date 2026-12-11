# Mod-ASCII
A Langulus plugin for rendering ASCII graphics

## Castle demo

Run `LangulusModASCIIDemo` from the build's `bin` directory so it can find the
modules and `data/assets/meshes/castle.obj`. Use the mouse to look around.
Hold W/S to move forward or backward along the view, A/D to strafe, Space to
go up, and Left Ctrl to go down. Movement stops on release or loss of focus;
it does not wait for keyboard auto-repeat. Startup and shutdown
diagnostics are written to `ascii-demo.htm` in the same directory.

The embedded Flow script in `demo/Main.cpp` creates the player's input
anticipators at startup. The mouse `Point` reaction reads its delta from `?`.
Each movement key runs its `Hold` reaction once per input update while pressed. SDL input
uses the device queues. A scripted `emit` instead queues events for listeners
on the current Thing and its descendants, to be handled on a later update.

The castle is lit by a sun that sweeps around it at a fixed 45-degree
elevation and a bright amber point light just above the tower's ground floor.
The sun's Flow script uses `move^1` to advance its yaw once per 16 ms Flow
tick, at one radian per minute. Longer frames can advance several Flow ticks.
Each layer can use any number of directional and point lights. Directional
lights use one shadow map; point lights use six, so additional shadow-casting
lights increase rendering cost. Maps are rebuilt as the scene is rendered
and sampled at the nearest texel, producing hard-edged shadows.
Create point lights with `Things::Light::Point`, `Tags::Color` (an `RGBA` color),
and `Tags::Size` (the light's range). An optional untagged `Real` scales the
intensity independently of range (default `1`). Place an instance on the
same entity to position or orient the light. Set `Things::Light::mCastShadows`
to `false` for fill lights.

After the depth-tested scene is drawn, the renderer adds glyphs at depth
breaks and sharp folds where the surrounding RGB colors are similar. The
palette includes straight and diagonal lines, inside and outside corners,
half-line endpoints, T-junctions, and crossings. Flat surfaces and edges
already visible through color stay unmarked.

Silhouettes favor a single contour rather than repeated strokes across the
same depth transition. With a perspective camera, distant strokes blend
toward the surface color without changing the surface itself. Stroke contrast
falls to half at 32 view-space units and continues toward zero.

Long sloped depth edges use offset scanlines (`‾⎺⎻-⎼⎽_`), side bars
(`⎸|⎹`), and intermediate diagonals (`⟋⟍`). Near a glyph-family cutoff,
the renderer traces farther along the contour to avoid alternating between
stroke styles. A shorter fit still places the stroke within each cell.
The exact appearance depends on the terminal font.
