# rigPlotComponent

![preview](examples/paths/img/preview.png)

Plotter domain **data** pack for RigKit. Bags of `CPath` (from **rigComponent** /
`rig.geometry.path`), layers, artboards, bed, pen, and the libraries that point
into them. No Update/Draw systems.

| Piece | Role |
|-------|------|
| `CPaths` | Layer stroke bag - colours, dash, fill rule, travel / 3D hops |
| `CPlotLayer` | Order, visibility, colour, name, tool, generator (identity only) |
| `CCompositePass` | Mask + blend for a layer |
| `CArtboard` / `CArtboardFixture` | Named board on the bed; fixture extras make a workzone |
| `CPlotDoc` / `CBed` / `CBedView` | Document session, bed singleton, mm / px view |
| `CToolSettings` | Feeds, Z, smooth leads, travel fillet, taper |
| `CPaintLibrary` / `CGradient` | Doc-owned paints that path indices point into |
| Path helpers | Flatten, dash, bounds, arcs, envelope - pure over POD |

Commands stay on general `CPath`. This pack owns the bag and the plotter
session around it. **rigPlotter** orchestrates; **rigSvg** / **rigGCode** /
**rigPlotProcessors** read the same fields.

## Example

[paths](examples/paths/) - an A5 sheet of layered `CPaths` on a `CArtboard`
(tumbling pentagram + projected icosahedron). The example presents with
**rigVaseRenderer** GPU SDF; this pack only supplies the data.

```bash
cmake -S examples/paths -B examples/paths/build
cmake --build examples/paths/build --target paths
./examples/paths/build/bin/paths/paths
```

From a RigKit checkout the same tree is `packs/rigPlotComponent/examples/paths`.

## Smoke

```bash
cmake --build examples/paths/build --target paths_smoke
```

## License

MIT.

## Style

Format first-party `src/` and `examples/` with clang-format before commit (never `third_party/`).

```bash
./tools/format.sh
./tools/install-hooks.sh    # once per clone - pre-commit formats staged C/C++
```

Hooks only look for `clang-format` on PATH and warn, without formatting, when it is missing. Put it on PATH:

- **Windows:** install [LLVM](https://github.com/llvm/llvm-project/releases) (enable "Add LLVM to the system PATH"), or `winget install LLVM.LLVM`, then open a new shell. Confirm: `clang-format --version`.
- **macOS:** `brew install clang-format`
- **Linux:** `sudo apt install clang-format`

From a RigKit host checkout, `tools\install-hooks.bat` / `./tools/install-hooks.sh` wires every pack repo. Full policy: [RigKit packs Style](https://github.com/rigkid/RigKit/blob/main/packs/README.md#style).

[API/docs](https://rigkid.github.io/rigPlotComponent/)
