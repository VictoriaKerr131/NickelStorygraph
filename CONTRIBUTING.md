# Contributing to NickelStorygraph

How to build the plugin and how the code is organized. To install or use it, see the [README](README.md).

## Architecture

NickelStorygraph has two components that communicate via subprocess calls and JSON:

- **Hook** (`hook/`) — A Qt5/C++ plugin that injects into Kobo's Nickel UI. Handles all UI rendering, menu items, dialogs, and user input. Spawns the CLI as a child process and reads its JSON output.
- **CLI** (`cli/`) — A Rust binary cross-compiled for ARM Linux. Contains all business logic: communication with the StoryGraph website (session auth, progress updates, journal, reviews, search), Kobo SQLite queries for reading position and annotations, ISBN extraction from EPUB metadata, and edition resolution.

## Building

The full build runs inside a Docker container using the [NickelTC](https://github.com/pgaskin/NickelTC) cross-compilation toolchain.

**Prerequisites:** Docker, [just](https://github.com/casey/just), [resvg](https://github.com/RazrFalcon/resvg)

```sh
# First time — build the toolchain image
just build-tc

# Build KoboRoot.tgz
just build-package

# Build and copy directly to a USB-connected Kobo (requires sudo)
just copy-package
```

Other useful commands:

| Command | Description |
|---|---|
| `just build-res` | Re-render SVG icons to PNG |
| `just build-hook` | Compile the Qt/C++ Nickel plugin only |
| `just build-cli` | Cross-compile the Rust CLI only |
| `just format` | Format all source files |
| `just clean` | Remove build artifacts |
| `just logs` | Stream logs from the Kobo over SSH (requires `KOBO_SERVER` and `KOBO_PASSWORD` env vars) |
