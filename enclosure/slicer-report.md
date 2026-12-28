# Slicer report

Written by `cad/slice_check.py` with PrusaSlicer-2.7.2: 0.4 mm nozzle, 0.2 mm layers, 3 walls, 15% infill, no supports.
**This is a simulation. None of these parts has been printed.**

| File | Result | Problems found without supports | Supports it would add if asked | PLA | Time |
|---|---|---|---|---:|---:|
| fit-test-back.stl | pass | Low bed adhesion | up to 1.0 mm high, inside shallow recesses | 7 g | 49m |
| fit-test-booster.stl | pass | Low bed adhesion | none | 1 g | 13m |
| fit-test-display-0.96in.stl | pass | none | none | 2 g | 10m |
| fit-test-display-1.3in.stl | pass | none | none | 2 g | 12m |
| fit-test-fasteners.stl | pass | none | none | 2 g | 14m |
| nudgling-back.stl | pass | Low bed adhesion | up to 1.0 mm high, inside shallow recesses | 14 g | 1h 38m |
| nudgling-carrier-0.96in.stl | pass | none | none | 2 g | 17m |
| nudgling-carrier-1.3in.stl | pass | none | none | 2 g | 17m |
| nudgling-keeper.stl | pass | none | none | 1 g | 8m |
| nudgling-shell-cat-1.3in.stl | pass | none | none | 31 g | 2h 51m |
| nudgling-shell-cat.stl | pass | none | none | 31 g | 2h 53m |
| nudgling-shell-classic-1.3in.stl | pass | none | none | 29 g | 2h 34m |
| nudgling-shell-classic.stl | pass | none | none | 30 g | 2h 39m |
| nudgling-visor-0.96in.stl | pass | none | none | 1 g | 11m |
| nudgling-visor-1.3in.stl | pass | none | none | 1 g | 8m |

"Low bed adhesion" means the part is tall for its footprint. Print it with a 5 mm brim.
