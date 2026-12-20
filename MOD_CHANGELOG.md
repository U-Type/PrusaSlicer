# PrusaSlicer Mod changelog

[Overview and build instructions](MOD_README.md) · [User manual](MOD_MANUAL.md) · [Branch history](https://github.com/U-Type/PrusaSlicer/commits/release-2.9.4-mod/)

This log covers changes specific to the fork. The upstream base for these releases is PrusaSlicer 2.9.4.

## v1.4 — Support tolerance and layer alignment

[81f2263](https://github.com/U-Type/PrusaSlicer/commit/81f226328fb744f32ed19972d191583b1220c75d)

- Added **Maximum unsupported seam offset**. The default is 25% of local extrusion width. A bare number sets millimetres. Zero restores the v1.3 support rule.
- Applied the allowance only to the preceding layer. Kept the current wall boundary, split-wall exclusions and 3D length checks.
- Converted the previous nozzle position into object coordinates before checking XYZ continuity.
- Added actual width and allowance to the selected join preview and skip reasons to text G-code for rejected join attempts.

## v1.3 — Zero retraction and reslicing

[3e4efee](https://github.com/U-Type/PrusaSlicer/commit/3e4efee81ff7bb3a82500b5a551b122b28b76d25)

- Removed the dependency on an active wipe routine, allowing zero-retraction profiles to use continuous seams.
- Suppressed the extra inward travel on planned rings. Shortened the requested blend span when needed to respect the distance limit.
- Improved numeric edit handling and added **Apply settings and re-slice**.
- Marked accepted XY and XYZ joins in exported G-code.

## v1.2 — Continuous seams and independent versioning

[6eb5b81](https://github.com/U-Type/PrusaSlicer/commit/6eb5b8186aa8150425bf3f4e4df54451b197c4ef)

- Added the optional seam planner, localized smoothing, alternating radial order and multi-perimeter spiral transitions.
- Added XYZ joining, extrusion fraction, floor and blend options, speed and acceleration overrides, and a maximum 3D distance.
- Added simulated and last-slice previews. Stored controls in the print preset.
- Added the mod version to the title bar and removed the unknown build placeholder.

## v1.0–v1.1 — Earlier fork baseline

[Source immediately before v1.2](https://github.com/U-Type/PrusaSlicer/tree/af939c1c8c96f1e7ff6dfbc54d5b327da127b754)

These labels are retrospective. The exact split between the two early versions has not been verified.

- Added the Modifications tab, Front seam positioning, Front/Rear alignment for auxiliary loops and concentric fill, painted seam centering and forced clockwise perimeters.
- Regenerated affected concentric paths when direction or seam settings changed.
- Included short-distance travel acceleration, persistent preview visibility choices and Ctrl+Shift+S for saving a project under a new name.
