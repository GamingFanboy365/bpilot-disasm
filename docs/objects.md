# Drawing objects and finding collisions

Two of the largest functions of the USA release, both ARM code in fast RAM. Read from the complete drafts in [`nonmatching/`](../nonmatching/README.md), which behave like the ROM on random states.

## Drawing: `obj_draw_all`

Limits: 128 sprite parts and 32 rotation/scaling sets a frame. An object that would go past 128 parts loses the rest of its parts.

**Things on the screen** (`gObjDrawList`: the race display) are placed directly. The average of their two scales decides how: `0x100` plain, above that scaled with double size, below that scaled.

**Things in the world** (`gObjDrawList2`):

1. Only objects within `0x20000` in x and z of a point ahead of the camera are looked at.
2. The camera's matrix has yaw and pitch, never roll. The depth has to be between `0x1000` and `0x40000`.
3. The size comes from a table of reciprocals of the depth. An object is left out when it would be 2 pixels or less to each side of its centre, more than twice its size, or off the screen.
4. Below three quarters of the size a **smaller version** of the picture is used if the file has one.
5. The picture is chosen in one of three ways:
   * *planes* (flag 2): the direction of the plane's up axis on the screen picks one of 128 x 65 entries of `gSpriteViewFrames`, mirrored for the other side. Seen almost straight from above or below, a single frame each is used.
   * *flag 1*: one of 32 directions around the vertical axis
   * the rest: the frame of the animation
6. Shadows (flag `0x80`) lie at height 0 and are sorted behind everything else.

**Particles** have 68 slots and four sizes, by life and depth.

At the end all parts are sorted by depth with a merge sort and copied to sprite memory in that order.

## Collisions: `obj_check_hits`

A frame is treated as `0x100` units of time.

1. Every moving object is tested against the fixed ones and against the moving ones after it. Five classes of weapons (`0x15`, `0x16`, `0x17`, `0x2B`, `0x2C`) skip the fixed ones.
2. Pairs are ruled out by a grid, by class, by the ghost state and by boxes that enclose the whole movement of the frame.
3. What is left is tested by shape: spheres, columns with a height, and two spheres that both move.
4. The **earliest** contact counts. All objects are moved to that moment, the two objects react, and the search starts again with the time that is left.
5. After more than 10 rounds all moving objects are put back to where they were at the start of the frame.

**The prototype** has the blue booster and the autopilot booster (`0x2D`, `0x2E`) in the rules for moving objects, the release in those for fixed ones. In both the planes of ghosts pass through them.

**Planes** bounce off each other along the line between them, by their mass. A heavy plane is not moved, and a plane in a boost takes a quarter of the push.

## Errors in the original

* The prototype does not check whether all parts of a sprite still fit into the 128 places of sprite memory; the release does and leaves the sprite out. With too many sprites the prototype's function writes past the end of its list. This was seen with random states, not in a race.
* In an enlarged sprite, a part above the screen makes all later parts of that sprite disappear.
* The list of contacts has 10 places and no check. The 11th and 12th overwrite saved registers; with 13 the function did not return in the test. Whether a race can get that far is not known.
