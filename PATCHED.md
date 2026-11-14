# wlroots 0.20.2 (henn)

This is upstream [wlroots](https://gitlab.freedesktop.org/wlroots/wlroots)
0.20.2 with local patches. Each patch lives on its own `henn/<name>` branch,
and `henn/main` merges all of them on top of the upstream release.

| Branch | Patch |
|---|---|
| `henn/fractional-snap` | Fractional-scale 1px blur fix |

## henn/fractional-snap

At a fractional output scale (for example 1.25), wlroots sometimes draws a
window 1px wider or taller than its buffer. Stretching by that pixel makes the
whole window look blurry. The patch draws the buffer at its own size when the
difference is 1px or less and the output is not rotated.

The change is in `types/scene/wlr_scene.c`.

This tree is used with the [henn-dotfiles/labwc](https://github.com/henn-dotfiles/labwc)
fork (labwc 0.20.3).

## Build

Install into a private prefix so it does not replace the system wlroots:

```sh
git clone -b henn/main https://github.com/henn-dotfiles/wlroots.git
cd wlroots
meson setup build --prefix="$HOME/.local/opt/wlroots-0.20-patched" --libdir=lib \
  --buildtype=release -Dexamples=false
ninja -C build
ninja -C build install
```

Build labwc against it:

```sh
PKG_CONFIG_PATH="$HOME/.local/opt/wlroots-0.20-patched/lib/pkgconfig" \
  meson setup build -Dc_link_args="-Wl,-rpath,$HOME/.local/opt/wlroots-0.20-patched/lib"
ninja -C build
```

The labwc binary then loads this wlroots through its rpath. Check with
`ldd build/labwc | grep wlroots`.

## Updating

To move to a newer wlroots release, rebase each patch branch onto the new tag,
then rebuild `henn/main` from the tag and merge the patch branches again:

```sh
git fetch https://gitlab.freedesktop.org/wlroots/wlroots.git --tags
git rebase --onto <new-tag> 0.20.2 henn/fractional-snap
git checkout -B henn/main <new-tag>
git merge --no-ff henn/fractional-snap
```

Then add this file back to `henn/main`.
