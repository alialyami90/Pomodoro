# Enclosure: Flora of Focus book

Design spec: [docs/enclosure-spec.md](../docs/enclosure-spec.md).

| Folder | Holds |
| --- | --- |
| `cad/` | Parametric CadQuery source. Every dimension is a named parameter. |
| `step/` | STEP export of the assembly (opens in Fusion 360, Onshape, FreeCAD). |
| `stl/` | One STL per printed part (P1 to P7). |
| `renders/` | Preview images. |

Exports are generated from `cad/`; regenerate them rather than editing by hand.
