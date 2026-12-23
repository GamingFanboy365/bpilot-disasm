# How the voxel prototype draws a frame

The renderer, its sky, and the walls of the course in the voxel build. See [voxel_prototype.md](voxel_prototype.md) for the game around them.

Everything here was read from the code. The renderer and the wall test were also run in the Unicorn emulator:

* **Renderer:** the ROM's code drew 480 pictures of made-up maps, half with each renderer. A plain model written from the description below gave the same pixels in all of them.
* **Walls:** 1600 random lines through two real courses were compared with a test of every triangle. Six gave another result, which fits the tolerance and rounding described below but was not looked into one by one.

Statements marked *(uncertain)* are conclusions nobody has seen on the screen.

## The frame

The race loop calls, in this order: input, objects, `camera_update`, `voxel_render`, sound, HUD, `obj_draw_all`, sprites. `voxel_render` (`0x08015828`, C in `src/voxel_render.c`) does four things:

1. It changes the page: bit 4 of `REG_DISPCNT` and bit 0 of `gVoxelPage`. Mode 4 has two pages; the one not shown is drawn.
2. It sets the horizon: `gVoxelHorizon = (gView.pitch >> 8) - 80`.
3. It calls the renderer, a copy in fast RAM made by `voxel_level_init`.
4. It turns palette colours 224-239 for water and lava.

`gView` (`0x03000940`) holds x, z and height with 8 bits of fraction, pitch, and yaw as a 16-bit angle with 8 more bits of fraction. 0x10000 is a full turn.

| | Courses | Boss stages |
|---|---|---|
| Frame | `voxel_draw_track_arm` `0x08016970` | `voxel_draw_boss_arm` `0x08015E30` |
| Sky | `voxel_fill_sky_track` `0x08016AD8` | `voxel_fill_sky_boss` `0x08015F98` |
| One column | `voxel_cast_ray_track` `0x08016D80` | `voxel_cast_ray_boss` `0x08016240` |
| Pixels | `voxel_plot_track` `0x080171D8` | `voxel_plot_boss` `0x08016698` |
| Map | 1024 x 1024 cells, 32 x 32 tiles | 512 x 512 cells, 16 x 16 tiles |

Each set is 2,864 bytes. The two differ in three instructions, all in the search for a tile: two masks (`0x1F0000` / `0xF0000`) and the shift for a row of the table (7 / 8).

## `voxel_draw_track_arm`: 120 columns

The argument is `gVoxelPage`. It picks one of four settings:

| Page | Lines | First pixel, bottom left |
|---|---|---|
| 0, 1 | 160 | `0x06009510`, `0x06013510` |
| 2, 3 | 128 | `0x06007710`, `0x06011710` |

Pages 2 and 3 are for a level with a panel, a picture of 240 x 32 pixels that `voxel_level_init` copies under the view once. Only the eight boss stages have it.

The function writes the number of lines and the camera's values into the code of the ray routine. It then calls that routine for columns 119 to 0:

* angle of column 119: yaw + 0x1500 (29.5 degrees);
* each column to the left: 0x59.99 less (0.49 degrees), so the view is about 59 degrees wide.

The routine returns the top line of the land in its column, which is kept for the sky. The sky is drawn last.

A column is two pixels wide because the code writes single bytes to video memory, where the GBA doubles them.

## `voxel_cast_ray_track`: one column

**Direction.** (sin, -cos) of the angle from a table of 513 values for a quarter turn, scaled to 2048. One step is exactly **one cell long**, whatever the direction, and does not grow with distance.

**The way through the map.** The first loop splits the ray into runs, one for each 32 x 32 tile it crosses, and puts them on the stack:

| Word | |
|---|---|
| 0 | the tile's entry in `gVoxelCells` (16 bytes: pointers to the heights and the colours, the tile's greatest height) |
| 1 | the place in the tile: x in the upper half, z in the lower half, 5 bits of cell and 11 of fraction |
| 2 | steps in this tile; -1 ends the list |

The steps to each border come from a table of 16,384 reciprocals. The smaller number is rounded up. The first sample lies one step in front of the camera. The runs end after `gVoxelViewDistance` steps, 360 or, in the credits, 420. Tile numbers wrap, so the map repeats without an end.

**Heights.** Nothing is divided per sample. The routine follows the line of sight of one screen row and keeps three values:

| Register | Value |
|---|---|
| r7 | height of that line at the present distance (21 bits of fraction) |
| r5 | its rise per step |
| r8 | height of one screen row at the present distance |

A step adds r5 to r7 and the column's cosine to r8. With `row` counted from the bottom, this means:

```
distance = 1 + step * cos(angle of the column)
height of the line of sight = camera height + distance * (gVoxelHorizon + row) / 64
```

So a cell appears `64 / distance` rows high for each unit of height. `obj_draw_world` uses the same 64 for the sprites, and 210 / distance pixels across. A unit of height is therefore drawn 0.3 times as large as a cell is wide.

The cosine table has 121 entries, 30 degrees to each side in steps of half a degree. It removes the bulge that equal steps along the ray would give.

**Each sample** compares the height of the cell with r7:

* lower: go on to the next step;
* the same or higher: call `voxel_plot_track`, then go on.

The land is drawn from the bottom up and from near to far, so no pixel of land is drawn twice. The routine stops when the column is full or the ray ends.

**Skipping tiles.** Before a run, the tile's greatest height is compared with the line of sight. If the whole tile lies below it, the run is skipped. In all 17 height maps that byte is the true maximum of every tile used.

The test needs the lowest point of the line in the run. It takes the far end while 80 or more lines are left, and the near end after that. This is right for a level view of 160 lines. With a pitch, or with the 128 lines of the boss stages, a line that still falls is measured at its near end, and a tile that would rise into view can be skipped. In the model this happened in 4 and 20 of 720 columns with made-up maps; whether it can be seen in a real level is *(uncertain)*.

## Code that writes itself

Two instructions of the first loop and one of the second depend on the direction, and the routine writes them before it runs. In the ROM their places hold a `mov r0, r0`.

| Place | Depends on | Instruction |
|---|---|---|
| steps to the x border | sign of the sine | `add r3, r0, #1` or `rsb r3, r0, #0x10000` |
| steps to the z border | sign of the cosine | `add r7, r1, #1` or `rsb r7, r1, #0x10000` |
| next place in the tile, 18 copies | sign of the cosine | `add r3, r3, r4` or `sub r3, r3, r4` |

The last one moves x and z with one addition. The step is stored so that its z half is never negative. The second loop is unrolled 18 times, so all 18 copies must be changed. A `swp` writes the first copy and returns the old instruction; if it is the same, the other 17 are left alone.

`voxel_plot_track` itself is never changed.

## `voxel_plot_track`: the pixels of one cell

It reads the colour of the cell, then repeats: one line less left, write the pixel, one row up on the screen, add the cosine to r5 and r8 to r7. It returns as soon as the line of sight passes over the cell.

These six instructions are written out **18 times** and the last copy jumps back to the first, so there is no limit to the rows a cell can fill. Pixels above the top of the screen are not written. Only the last copy leaves the column when it is full; otherwise the caller does so at the end of the run.

The function is 444 bytes long. The 67 KB up to the next function are not code: after the cosine table and four words, `0x080174B0` starts the reciprocals (64 KB) and `0x080274B0` the sine table. Both renderers use these two.

## The sky

A picture column above the land has two parts.

**Plain sky** is colour 1. The routine keeps the last line of it for each column and for each page, and only fills lines that were not sky the last time. The colour of the lines comes from a gradient: an HDMA transfer changes colour 1 on every line, and `voxel_sky_hdma_update` switches it every frame between two positions one colour apart.

**The panorama** is a picture of 128 columns: a table of 128 offsets, then for each column the number of empty lines, padding to four bytes, and the pixels down to line 160. The part between the empty lines and the land is drawn again in every frame.

Bits 16-22 of `gView.yaw` choose the first column. A column of panorama is therefore 1.4 degrees, and the picture repeats after half a turn. The 120 columns on the screen show 169 degrees of it in a view of 59 degrees, so it is squeezed to about a third.

**A mistake:** the pixels are copied four at a time, and the jump into the rest skips one too many. If the number of lines is not a multiple of four, the last one, just above the land, keeps what was there before. This happened in the emulator as well. In the game it should show as single leftover pixels along the skyline *(uncertain)*.

## Walls

The land is only a picture. Planes, eggs and the camera collide with a separate mesh, loaded by `bsp_load`; all of its 18 versions consist of triangles.

| Structure | |
|---|---|
| node | front child, back child, first polygon |
| polygon | normal (2.14), pointers to its corners, distance, number of corners, which two axes to use, step to the next polygon of the node |

`bsp_ram_init` copies `0x080278C0`-`0x08027CC0` to fast RAM and sets `gBspTraceFunc`. A trace has two points, each x, z, height with 8 bits of fraction.

`bsp_trace_segment` (`0x08027910`):

1. `plane_dist_segment_ends` gives the distances of both points from the plane of the node. A distance of up to 0x33, a fifth of a unit, counts as 0 in this test.
2. If both are on one side, only that child is searched. If the child is missing, nothing is hit.
3. Otherwise the crossing point is worked out with 20 bits of fraction. The division is a routine of the sound engine.
4. The near half is searched first, by recursion.
5. Then the polygons of the node are tested at the crossing point, and last the far half.

So the first hit is the nearest one. It ends the whole search at once: the stack is reset and the polygon and the point are returned.

`poly_side_test_2d` (`0x08027BE0`) ignores one axis and tests the point against three edges with cross products. It allows half a unit beyond an edge, measured with |dx| + |dy| as the length. This closes gaps between triangles. The side from which a line comes does not matter. `poly_contains_point_2d` does the same for any number of corners and one whole unit, but nothing calls it.

Used by:

* **`track_collide_slide`**, for planes, eggs, the saucer, explosions and the camera that follows the plane: moves the end of the movement back out of the wall, 1 unit in front of it, and tries again up to three times. If that is not enough, the starting point is taken.
* **`track_trace`**: the boulder, which bounces off the wall it hits. **`track_floor_height`** uses it to find the floor below a Cheato page.
* **`line_of_sight_blocked`** (`0x08028240`): whether a wall stands between two points. Fire eggs, ice eggs and the saucer ask it before they choose or keep a target.
* **`obj_list_frustum_split`** (`0x08027CC0`): sorts out objects outside the four edges of the view from `voxel_calc_frustum`, then those behind a wall. An object may be some units outside the left and right edge and is still drawn (`Object.viewMargin`): 1 for eggs and other weapons, 3 for the characters beside the track, 8 for planes, plants and arrow signs. The far and near edge have no such margin. The wall test looks at one point of the object only.

The renderer keeps no depth, so hills never cover a sprite; only these walls hide it, and then all of it.

`obj_draw_world` and `world_to_screen` put the horizon at line 80 and do not use the pitch. In the boss stages, whose land has 128 lines, the land's horizon in a level view is at line 47. Whether sprites and land fit together there was not looked at *(uncertain)*.
