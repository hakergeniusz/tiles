# Tiles

The classic **2048** puzzle as a native Linux desktop app, written in
[Blood](https://github.com/anomalyco/blood) with GTK4 and libadwaita via
[blood-gtk](https://github.com/nskier/blood-gtk).

Styled after [play2048.co](https://play2048.co), with animated tile slides and
merge pops.

## Features

- Classic 4×4 2048 gameplay with ~110 ms slide and ~190 ms merge/spawn pop animations
- Three color modes: **Light**, **Sepia** (the classic cream) and **Dark**, switchable from the hamburger menu and remembered between runs
- Keyboard (arrows, WASD, HJKL) and on-screen controls
- Score + persisted best score (`$XDG_DATA_HOME/tiles/best`)
- Win / game-over overlays keeping the board visible beneath the panel; keep playing after reaching 2048
- Native GNOME About window with app icon, version, links, credits and license
- Single-file Flatpak bundle and Debian package

## Build from source

Requires Blood 0.0.26 (`blood` on `PATH`) and GTK4/libadwaita development libraries.

```sh
cd blood
blood pkg lock
blood test --release
blood build --release tiles.main -o tiles
./tiles
```

The Flatpak manifest is `packaging/flatpak/io.github.hakergeniusz.Tiles.json`.
Build a bundle with:

```sh
flatpak-builder --user --force-clean --state-dir=dist/fp-state \
  --repo=dist/fp-repo dist/fp-build packaging/flatpak/io.github.hakergeniusz.Tiles.json
flatpak build-bundle dist/fp-repo tiles-51.0.0-x86_64.flatpak io.github.hakergeniusz.Tiles master
```

The Debian package can be built after compiling with
`packaging/deb/build-deb.sh`.

## Controls

| Input | Action |
|---|---|
| Arrow keys / WASD / HJKL | Slide tiles |
| On-screen arrows | Slide tiles |
| `New Game` button | Restart the round |
| Hamburger menu → Color Mode | Light / Sepia / Dark mode |
| Hamburger menu → About Tiles | Native About window |

## License

The Blood rewrite is licensed under **MITNC-1.0-Contributor** (see `LICENSE`). The original
MIT-licensed Tiles code and `blood-gtk` remain under the MIT License; their
notices are preserved in `NOTICE` and `LICENSES/`.

MITNC-1.0-Contributor excludes Anthropic PBC and its affiliates from using
the work, including for model training, evaluation, or product use.
Independent users may still use Claude and Claude Code for their own
non-Anthropic work in ephemeral sessions. See [`AGENTS.md`](AGENTS.md) for the
practical Claude and AI-agent rules.

