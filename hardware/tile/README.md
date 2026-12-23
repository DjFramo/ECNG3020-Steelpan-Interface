# Tile cut files

Millimetres, 1:1, seen from above with the lead (outer) edge at the bottom and the vent edge on the left.
Dimensions come from the Tile Construction Package, sections 3 and 5. Do not cut a full spacer until the
press test (Tile build guide, step 3) has picked the hole size.

| File | Material | Quantity |
|---|---|---|
| `dxf/base_or_lid_330x330.dxf` | 3 mm EVA (base), 2 mm EVA (lid) | 10 + 10 |
| `dxf/bezel_330x330.dxf` | 3 mm EVA | 10 |
| `dxf/spacer_300x300_holeNN.dxf` | 2 mm EVA | 12, one hole size only |
| `dxf/pet_plate_300x300.dxf` | 0.2 mm PET | 24 |
| `dxf/sample_spacer_125x165_holeNN.dxf` | 2 mm EVA | 1 of each: 20, 25, 30 (35 is a fallback) |
| `dxf/sample_plate_125x165.dxf` | 0.2 mm PET | 2 per sample |
| `svg_cricut/spacer_holeNN_holes_only.svg` | 2 mm EVA, pre-cut to 300 mm square | holes and slots only; finish the last 8 mm of each slot by knife |
| `Tile templates.pdf` | Letter paper, print at 100 % | pages 1 to 6 first |

`source/` holds the Python that draws every file.
