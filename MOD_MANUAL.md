# PrusaSlicer Mod v1.4 user manual

[Build and update](MOD_README.md) · [Version history](MOD_CHANGELOG.md) · [Troubleshooting](#troubleshooting)

## First comparison

Use one circular, hollow FFF part with two adjacent perimeters. A short section of a bellows works well. Keep native Spiral vase off. Save a copy of your print preset.

1. In **Modifications**, select **Rear** and turn on **Force clockwise perimeters** to align the directions. Leave **Enable continuous seams** off. Slice and save a baseline G-code file.
2. Enable continuous seams. Select **A**, set **XY blend span** to **0 mm**, leave **Alternate radial order** off and uncheck **Join eligible layer changes in XYZ**. Set **Continuity** to **100%** and **Seam speed** to **0**. Select **Apply settings and re-slice**. This isolates direct extrusion between adjacent perimeters.
3. Change only the span to **1 mm**. Compare the curved connection with the direct one in the toolpath preview.
4. Enable alternating order and XYZ joining. Check the start of the next layer. Try **B** with the same settings to compare the radial transition.
5. Inspect the tightest folds and any separated walls before printing. Look for excess buildup, thin spots and unintended bridges. Change one control at a time on a short test print.

To restore normal seam travel, clear **Enable continuous seams** and re-slice. This preserves your tuning. Seam position and forced clockwise direction are independent controls. Restore their original values too if you want the exact starting preset.

## Choosing a path

| Desired path | Settings | What to expect |
|---|---|---|
| Direct connection | A, span 0 | Straight segment between eligible endpoints. The head may slow at the two corners. |
| Local smoothing | A, positive span | A short curve follows the incoming and outgoing directions. The rest of the loop keeps its original path. |
| Alternate order | A, alternate on | Inner to outer on one layer, then outer to inner on the next. This can shorten the return travel. |
| Multi-perimeter spiral | B, positive span | The nozzle winds between radii near the seam. Radial order alternates automatically. Eligible XYZ joins ease the rise into the next loop. |

Radial order determines which ring prints first. Clockwise direction determines how the nozzle travels around each ring. Mode B keeps most of each loop at a fixed height. Native Spiral vase distributes the rise around a single outline and disables this planner.

## Continuous seam controls

These settings live in **Modifications**. Press Enter or leave a numeric field to commit an edit. Use **Apply settings and re-slice** for an explicit refresh. Save the print preset to reuse it and save the 3MF to retain the project configuration.

| Control | Default | Effect |
|---|---|---|
| Enable continuous seams | Off | Master switch for the experimental planner. |
| Mode | A | Localized smoothing or multi-perimeter spiral. |
| Alternate radial order each layer | Off | Optional in A, automatic in B. |
| Join eligible layer changes in XYZ | On | Allows extrusion while moving to the next layer. A failed XYZ join can leave the same-layer joins intact. |
| Use a floor instead of blending | Off | Clamps the modeled profile to the selected fraction. Blending raises the entire transition profile toward normal. |
| Continuity | 50% | Sets the connector's target relative to normal material per distance. Zero bypasses planning. |
| XY blend span | 1 mm | Maximum length borrowed along adjacent loops for smoothing. May shorten to fit the 3D limit. |
| Maximum 3D transition | 1.5 mm | Caps both the original transfer and the total replacement path. Zero disables planning. |
| Maximum unsupported seam offset | 25% | Allows limited overhang beyond the previous layer. Enter a number in mm or append a percent sign. |
| Seam acceleration | 2500 mm/s² | Requested print acceleration on an extruding connector. Zero inherits. |
| Seam speed | 0 mm/s | Zero inherits perimeter speed. A positive value is an absolute speed in mm/s. |

**100% continuity does not guarantee constant motor speed or nozzle flow.** The planner specifies material per distance. At a lower actual head speed, filament feed per second can fall too. A seam speed of 1 means 1 mm/s, even when the perimeter prints at 11 mm/s. The firmware can further limit acceleration and corner speed.

### Distance and support

For a conventional layer change, the original distance includes the separate vertical rise and horizontal travel. The replacement length adds the 3D lengths of all connector segments. The shorter of the configured limit and the retraction travel threshold constrains the join. Increasing the distance limit cannot resolve a support rejection.

At 0.58 mm local extrusion width, **25%** allows 0.145 mm of unsupported centerline. Enter **0.15** for a fixed 0.15 mm or **0** for strict support. The input accepts 0–10 mm or 0–100%. A percentage follows the outgoing path width as it changes. The field shows a preset or example calculation. Select an actual join to see the width used there.

The allowance expands the lower support check only. The connector must remain inside the current wall. Separate wall groups still fall back. These checks concern the path centerline. Inspect bead coverage and clearance separately.

## Reading the preview and export

Transition **0** shows an example with a 0.527 mm gap. The timing estimate assumes rest at both ends. Select an available positive number to inspect an accepted join from the last slice. The index counts joins in planning order, up to 4096. Read the layer number above the graph. A layer may contain several joins.

The green curve shows the target percentage by segment. The dashed curve illustrates dry travel. The top view shows the connector. Neither measures actual filament flow. Re-slice after an edit before comparing the last-slice result.

For a definitive check, export **plain text G-code** with comments retained. In PowerShell, replace the filename below with your export.

```powershell
$file = '.\Bellows.gcode'
Select-String -LiteralPath $file -Pattern '^;MOD_SEAM:(XY|XYZ)$' |
    Group-Object -Property Line | Select-Object Count, Name
Select-String -LiteralPath $file -Pattern '^;MOD_SEAM_SKIP:' |
    Group-Object -Property Line | Sort-Object Count -Descending | Select-Object Count, Name
```

| Comment | Meaning |
|---|---|
| `;MOD_SEAM:XY` | Accepted connection on one layer. |
| `;MOD_SEAM:XYZ` | Accepted connection while changing height. |
| `;MOD_SEAM_SKIP:XY` | A radial join failed. The planner discarded that group of changes. |
| `;MOD_SEAM_SKIP:XYZ` | Normal layer change retained. The text after the marker gives the reason. |

Early eligibility checks can skip a layer without emitting a rejection comment. The presence of `sc_enabled = 1` in the settings footer alone does not prove a connection was printed.

## Troubleshooting

| Symptom | What to check |
|---|---|
| No joins anywhere | Use a single tool and instance, positive default acceleration, linear paths and two or more nearly circular loops. Disable ramped lift and native Spiral vase. Check continuity, distance and the retraction travel threshold. |
| Some folds revert to normal travel | For **previous layer support**, compare 0 and 25% at the same layer. For **current wall boundary**, reduce the span. Support allowance cannot override that boundary. |
| XY joins work but XYZ joins do not | Check the XYZ checkbox, layer-change retraction, custom layer scripts, changes in ring count and the preceding layer. Comments and simple G92 E0 resets are accepted. |
| Wrong direction or inconsistent joins | Try a common Front or Rear seam and Force clockwise perimeters. Check the result after re-slicing. |
| Normal travel near a split | Expected when walls separate. Keep the gap clear. |
| Settings changed but preview looks identical | Press Enter, apply and re-slice, then inspect a new text export. A change in flow can leave the XY geometry unchanged. |

The planner skips the first layer and requires a single ring-shaped section with one hole on both layers. It also excludes complex layers with skirt, brim, supports, infill or ironing, and paths with bridges, arcs or nonstandard extrusion fractions. A normal travel move can have zero extrusion without any filament retraction.

## Other fork features

- **Seam position** offers Random, Nearest, Aligned, Rear and Front. Front and Rear also guide skirt, brim and concentric solid-fill starts. Painted seam placement favours the middle of a painted stripe.
- **Force clockwise perimeters** applies to closed inner and outer loops. It also covers applicable concentric and Arachne internal-solid rings. The setting supports per-object overrides. Other infill patterns, skirt and brim retain their own directions.
- **Travel short distance acceleration** is in Print Settings under acceleration controls. It affects eligible short travel to external perimeters below the retraction travel threshold. Zero leaves normal travel acceleration in effect. The separate seam acceleration setting applies to extruding joins.
- **Preview** remembers legend and visualization visibility. **Ctrl+Shift+S** saves a project under a new name. The Modifications tab occupies the former Printables tab.
