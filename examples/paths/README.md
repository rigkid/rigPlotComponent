# paths

Example for **rigPlotComponent** - **The Star (XVII)** as a portrait A5 card
of layered `CPaths`. The card stands in world space with rounded corners.
Front and back are inked faces; a tumbling pentagram and icosahedron are
projected onto those faces as 2D strokes.

The camera stays pinned on the card centre. Left-drag spins the card around
the axis perpendicular to the stroke (trackball); flick speed matches the
drag, then the card coasts. Wheel dollies in and out without panning.

```bash
cmake -S . -B build
cmake --build build --target paths
./build/bin/paths
```
