# Universal Analyzer

Version 1.0.0 · MayuuniX

## What it does

Inspects a directory tree, identifies projects, counts source/config/doc/image/
media/archive/binary/data files per project, detects build systems and version
control, detects primary language, and produces evidence-linked verdicts with
confidence levels (confirmed / correlated / inferred / unknown).

## Architecture

Engine and faces are separated.

- `libanalyzer.a` — no GUI deps. Walk, classify, count, verdict.
- `analyzer-cli` — text face. Same engine.
- `analyzer-gtk` — GTK3 face. Same engine.

Adding a new face means one new file linking `libanalyzer.a`.

## Files

- `src/analyzer.h` — core engine contract (Finding, Confidence, ScanOpts)
- `src/analyzer_projects.h` — project/component/verdict API
- `src/engine.c` — tree walker, emits Finding callbacks
- `src/engine_projects.c` — project detection, file categorization, verdicts
- `src/gui_gtk.c` — GTK3 window: sidebar, CPU/RAM graphs, project list, detail
- `src/gui_cli.c` — CLI face
- `src/settings.c` — persists theme/language/last_root
- `src/i18n.c` — English, isiZulu, Chinese, Português
- `src/sysmon.c` — /proc reader for CPU/RAM, network state
- `src/themes.c` — 5 CSS themes

## Themes

1. Midnight
2. Solarized Dark
3. Monokai
4. Light
5. High Contrast

## Languages

English · isiZulu · Chinese · Português

## Verdict confidence levels

- `confirmed` — directly observed (file present, extension, header byte)
- `correlated` — inferred from agreeing evidence
- `inferred` — single soft signal (test dir absent → "no tests")
- `unknown` — not enough evidence
- `not_checked` — scan does not cover this

## Design principles

- Read-only by default
- No daemons, no background processes
- Offline — no network calls
- Single window, maximized by default
- Depends only on libgtk-3-0 + libc

## Build

    ./build.sh

## Run

    ./build/analyzer-gtk
    ./build/analyzer-cli ~/mayuunix
    ./build/analyzer-cli --detail ~/mayuunix/universal-forge

## Package

    ./packaging/build-deb.sh
    sudo dpkg -i build/universal-analyzer_1.0.0_*.deb

## License

MIT
