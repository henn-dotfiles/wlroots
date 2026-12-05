# wlroots master (henn)

This is upstream [wlroots](https://gitlab.freedesktop.org/wlroots/wlroots)
master (0.21.0-dev) with local patches. Each patch lives on its own
`henn/<name>` branch, and `henn/main` merges all of them on top of upstream
master.

| Branch | Patch |
|---|---|
| `henn/fractional-snap` | Fractional-scale 1px blur fix |
| `henn/headless-fixed-modes` | Headless outputs accept fixed modes; output management announces added modes |
| `henn/cursor-mirror` | `wlr_cursor_add_mirror_output()`: draw the cursor on an output outside the layout |
| `henn/scene-passive-output` | `wlr_scene_output_set_passive()`: a scene output that renders but isn't a surface's output |
| `henn/scene-output-clip` | `wlr_scene_output_set_clip()`: a scene output shows only a box of the scene, black elsewhere |

`henn/output-mgmt-custom-mode` (send a custom mode to clients when a
mode-less head is enabled) was dropped: upstream merged the same change as
5de9e1a9.

## henn/fractional-snap

At a fractional output scale (for example 1.25), wlroots sometimes draws a
window 1px wider or taller than its buffer. Stretching by that pixel makes the
whole window look blurry. The patch draws the buffer at its own size when the
difference is 1px or less and the output is not rotated.

The change is in `types/scene/wlr_scene.c`.

## henn/headless-fixed-modes

A compositor can fill a headless output's mode list, for example to make a
virtual display offer the modes of the device it streams to. The headless
backend now accepts a fixed mode from that list instead of asserting on it,
and uses its refresh rate for the frame timer.

`manager_update_head()` in output-management-v1 sent new modes to clients
but reported no change, so no `done` event followed and clients kept the old
mode list. It now reports a change when modes were added.

## henn/cursor-mirror

`wlr_cursor` only draws on outputs in its layout. labwc mirrors an output by
taking it out of the layout and rendering another output's area on it, so
the cursor needs a way onto that output. `wlr_cursor_add_mirror_output()`
creates an output cursor there, placed at the layout position minus the
mirrored area's origin. It follows the cursor image like the other output
cursors, and the cursor can't move onto the mirror. It is dropped when the
output is destroyed, joins the layout or the layout is detached.

The change is in `types/wlr_cursor.c`, with a test in
`test/test_cursor_mirror.c`.

## henn/scene-passive-output

A mirror output's scene output covers the same area as the output it
mirrors. Scene buffers count every output that covers them, and on a tie
the later output becomes the primary one, so surfaces would take the
mirror's scale and frame timing. `wlr_scene_output_set_passive()` keeps a
scene output rendering while buffers ignore it: no enter/leave, never the
primary output, no frame done.

The change is in `types/scene/wlr_scene.c`, with a test in
`test/test_scene_passive.c`.

## henn/scene-output-clip

A mirror of an output with another aspect ratio has bars around the mirrored
area. Without a clip, the bars show whatever lies next to that area, such
as windows hanging off the mirrored output, even while the session is
locked. `wlr_scene_output_set_clip()` limits a scene output to a box: nodes
outside it are skipped, clipped parts of a node don't cull the black
background, and direct scanout is off while a clip is set.

The change is in `types/scene/wlr_scene.c`, with a pixel test in
`test/test_scene_clip.c`.

This tree is used with the [henn-dotfiles/labwc](https://github.com/henn-dotfiles/labwc)
fork (labwc master, branch `henn/wlroots-0.21`).

## Build

wlroots master needs libdrm >= 2.4.134 and wayland-protocols >= 1.48. The
[henn-dotfiles/desktop](https://github.com/henn-dotfiles/desktop) installer
builds both into `/opt/henn` and then this tree:

```sh
export PKG_CONFIG_PATH=/opt/henn/lib/pkgconfig:/opt/henn/share/pkgconfig
meson setup build --prefix=/opt/henn --libdir=lib --buildtype=release \
  -Dexamples=false -Dxwayland=enabled -Dc_link_args=-Wl,-rpath,/opt/henn/lib
ninja -C build
sudo ninja -C build install
```

The rpath makes wlroots load the libdrm in `/opt/henn/lib` instead of the
older system one. labwc is built against it the same way and finds it
through its own rpath (`ldd labwc | grep wlroots`).

## Updating

Rebase `henn/main`, with its merges, onto the new upstream master. That moves
every `henn/*` branch with it:

```sh
git fetch upstream
git rebase --rebase-merges --update-refs --onto upstream/master <old-base> henn/main
```

A branch whose change landed upstream ends up empty: delete it and drop it
from this file.
