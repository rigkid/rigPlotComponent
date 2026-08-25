# paths

Example for **rigPlotComponent** — an A5 sheet of layered `CPaths` on a `CArtboard`.
Three pens (frame, star, solid). Crop marks and border loops read
`CCropmarkSettings` / `CBorderSettings`. Flatten + dash live in this pack;
the example strokes the flattened polylines and shows FPS in the corner as
plotter-style digits.

A tumbling pentagram and a projected icosahedron rotate in Update. Present
is **rigVaseRenderer** GPU SDF (one quad per segment).

```bash
cmake -S . -B build
cmake --build build --target paths
./build/bin/paths/paths
```
