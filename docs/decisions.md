# Design Decisions

Each entry records: the options considered, the choice made, the reason, and the date.

---

## D-001 — Repository structure (2026-11-24)

- **Options:** (a) one CubeIDE project with build configurations for bootloader and app;
  (b) two separate CubeIDE projects in one git monorepo.
- **Choice:** (b) two projects, `bootloader/` and `app/`, plus `tools/` and `docs/`.
- **Reason:** separate linker scripts, startup code and CubeMX configurations are much
  clearer as separate projects. A single repo keeps them versioned together.
- **Note:** the `app/` folder holds a CubeIDE project still named `App` (only the
  folder was renamed, which avoids editing `.project`, `.cproject` and `.ioc`).

## D-002 — What goes into git (2026-11-24)

- **Committed:** `.ioc`, `.project`, `.cproject`, `.mxproject`, `.settings/`, `Core/`,
  `Drivers/`, linker scripts, Python tools, docs.
- **Ignored:** `Debug/`, `Release/`, build artifacts (`.elf/.bin/.hex/.map/.list`),
  the workspace `.metadata/`, and all key material (`keys/`, `*.pem`, `*.key`).
- **Reason:** anyone can rebuild the project from the sources. `Drivers/` is committed so
  the build does not depend on the locally installed CubeMX firmware package version.

---

## Flash memory map

_To be defined in Phase 1/2. STM32F411RE sectors for reference (RM0383, §3.3):_

| Sector | Address range             | Size   |
|--------|---------------------------|--------|
| 0      | 0x0800_0000 – 0x0800_3FFF | 16 KB  |
| 1      | 0x0800_4000 – 0x0800_7FFF | 16 KB  |
| 2      | 0x0800_8000 – 0x0800_BFFF | 16 KB  |
| 3      | 0x0800_C000 – 0x0800_FFFF | 16 KB  |
| 4      | 0x0801_0000 – 0x0801_FFFF | 64 KB  |
| 5      | 0x0802_0000 – 0x0803_FFFF | 128 KB |
| 6      | 0x0804_0000 – 0x0805_FFFF | 128 KB |
| 7      | 0x0806_0000 – 0x0807_FFFF | 128 KB |
