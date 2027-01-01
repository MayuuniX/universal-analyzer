MAYUUNIX UNIVERSAL ANALYZER
===========================

One native GTK3 desktop application. Local-first. Offline by default.
A single core engine with faces for GTK3 and CLI.

Version: 3.1.0
Creator: Mayuuej (Mayuu) / MayuuniX project
Licence: MayuuniX Open Licence v2.0 — South Africa governing law

WHAT IT IS
----------
A project-study and reverse-engineering workbench. Inspects source, binaries, and system state.
Produces evidence-linked verdicts. Read-only by default.

WHAT IT DOES
------------
  Scan        Find project roots. Count source, docs, config, binaries.
  Global      Scan /usr/bin, /opt, /var/www and ~ for projects and apps.
  Interrogate Ask entry points, GUI points, fork points with exact line numbers.
  Detect      Identify OS, distro, kernel, desktop, session, init system.
  Inspect     Read ELF headers, symbols, dynamic dependencies, GUI toolkit.
  Security    Audit PIE, NX, Canary, RELRO.
  Measure     Run an executable. Sample CPU and RAM from /proc.
  Trace       Count syscalls via ptrace.
  Harvest     Scan system for .deb, .whl, .so, .tar and feed
              Forkextractor and Universal Forge.
  Export      Write a full text dossier of the current root.
  Log         Append scan timestamps to tinydata.

HOW TO OPEN
-----------
  From your application menu: Universal Analyzer
  Or type:  universal-analyzer
  Or CLI:   analyzer-cli <root>

WHERE ITS DATA LIVES
--------------------
  ~/.config/universal-analyzer/settings.conf    theme, language, last root
  ~/mayuunix/tinydata/universal-analyzer.log    scan history with timestamps

LIMITS
------
  · Counts are extension-based. No AST parsing or call-graph is built yet.
  · Binary inspection reads dynamic headers only. No disassembly.
  · Measure samples /proc. It does not hook system calls or trace.
  · GUI depends only on GTK3. No web engine.

Contact
-------
Mayuuej (Mayuu)
mayuujay@gmail.com
