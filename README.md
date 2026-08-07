# rigPlotComponent


![preview](examples/paths/img/preview.png)


Plotter domain **data** pack: `CPaths` bags (commands are general `CPath` from
**rigComponent** / `rig.geometry.path`), `CGradient` / `CPaintLibrary`, layers,
zones, pen, injections, placement. No systems.

## Hero

![preview](examples/paths/img/preview.png)


[paths](examples/paths/) — CPath / CPaths flatten smoke as a line mesh.

```bash
cmake -S examples/paths -B examples/paths/build
cmake --build examples/paths/build --target paths
./examples/paths/build/bin/paths/paths
```

[API/docs](https://rigkid.github.io/rigPlotComponent/)
