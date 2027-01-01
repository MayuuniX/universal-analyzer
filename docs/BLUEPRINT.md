# MayuuniX Universal Analyzer

## Purpose
Inspect a project from source to compiled binary. Map dependencies,
libraries and system state. Produce a technical verdict with evidence.

## Architecture
One monolithic C core engine. GTK3 and CLI are faces over the same API.
No GUI types leak into the engine.

## Workspaces
- Projects: scan roots, count components, detect build systems
- System: OS, kernel, desktop environment, init system
- Packages: /var/lib/dpkg/status reader
- Apps: /usr/share/applications parser
- Measure: fork/exec sampler for CPU and RAM
- Report: plain text dossier export

## GUI and dependencies
C, GCC, GTK3, GLib and POSIX system interfaces.
pkg-config is used by the build script.
No browser engine or JavaScript runtime is required.

## Analysis policy
The project scan is read-only. It inventories source, docs, config and binaries.
It does not execute target binaries automatically.
Measurement requires explicit authorization through the Measure view.

## Boot policy
The scan skips .hg, .mvcs, .git, node_modules, build, and target.
Global scan covers ~/mayuunix, ~/, /opt, /usr/local, /srv, /var/www, /root.

## Current limitations
Component counts are extension-based rather than AST-parsed.
Binary inspection reads ELF headers and dynamic dependencies.
No symbol table or disassembly is produced yet.
