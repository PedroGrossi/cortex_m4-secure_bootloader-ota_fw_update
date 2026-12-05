# Design Decisions

Each entry records: the options considered, the choice made, the reason, and the date.

---

## D-001 — Repository structure (2026-11-24)

- **Options:** (a) one CubeIDE project with build configurations for bootloader and app;
  (b) two separate CubeIDE projects in one git monorepo.
- **Choice:** (b) two projects, `bootloader/` and `app/`, plus `tools/` and `docs/`.
- **Reason:** separate linker scripts, startup code and CubeMX configurations are much
  clearer as separate projects. A single repo keeps them versioned together.
- **Note:** only the folder was renamed (`App/` → `app/`); `.project` and `App.ioc` still
  say `App`. Because the project sits directly in the workspace folder, CubeIDE imports it
  as **`app`** (folder name), so build outputs are `app/Debug/app.elf|.map|.list`.

## D-002 — What goes into git (2026-11-24)

- **Committed:** `.ioc`, `.project`, `.cproject`, `.mxproject`, `.settings/`, `Core/`,
  `Drivers/`, linker scripts, Python tools, docs.
- **Ignored:** `Debug/`, `Release/`, build artifacts (`.elf/.bin/.hex/.map/.list`),
  the workspace `.metadata/`, and all key material (`keys/`, `*.pem`, `*.key`).
- **Reason:** anyone can rebuild the project from the sources. `Drivers/` is committed so
  the build does not depend on the locally installed CubeMX firmware package version.

## D-003 — Flash partitioning principle (2026-12-01)

- **Constraint:** flash is programmed per byte/word (bits 1 → 0 only) but erased per
  **sector** (RM0383 §3.5). The F411 has a single bank with unequal sectors.
- **Choice:** every region that must be erased independently gets **its own sector(s)**;
  no sector is shared between two regions.
- **Reason:** erasing one region (e.g. a slot before an update) must never destroy
  another (e.g. metadata or the bootloader).

## D-004 — Bootloader size: sectors 0–2, 48 KB (2026-12-01)

- **Options:** 16 KB (sector 0), 32 KB (sectors 0–1), 48 KB (sectors 0–2).
- **Choice:** 48 KB, sectors 0–2 at `0x0800_0000`.
- **Reason:** the bootloader must start at `0x0800_0000` (reset vector table). It is ~8 KB
  today but will grow with AES, SHA-256 and signature verification in Phase 4 (+10–30 KB
  depending on the library). Growing it later would shift every other address.

## D-005 — Metadata in its own sector: sector 3, 16 KB (2026-12-01)

- **Choice:** sector 3 at `0x0800_C000`, although metadata is only a few dozen bytes.
- **Reason:** updating metadata requires erasing its sector; sharing a sector with a slot
  or the bootloader would erase those too.
- **Open point (Phase 2):** erase + rewrite is not power-loss safe. Options to evaluate:
  two copies with a sequence number (may need a second sector), or append-only records
  inside the sector.

## D-006 — Slots A and B: sectors 6 and 7, 128 KB each (2026-12-01)

- **Choice:** slot A = sector 6 (`0x0804_0000`), slot B = sector 7 (`0x0806_0000`).
- **Reason:** both slots must be the **same size**, because either one can become the
  passive slot and must hold any release. Sectors 6 and 7 are the only symmetric large
  pair. 128 KB is well above the expected app size (~30–60 KB with FreeRTOS + HAL).

## D-007 — An image only runs from the slot it was linked for: two builds per release (2026-12-01)

- **Problem:** the linker writes absolute addresses into the image (vector table,
  function pointers, constant addresses). An image linked for `0x0804_0000` does not
  work when copied to `0x0806_0000`.
- **Options considered:**
  - **A. Two builds per release:** link each version twice (slot A / slot B). The device
    reports its passive slot and receives the matching image. True A/B, rollback is just a
    flag change, simple bootloader. Cost: two link configurations, protocol must
    identify the target slot.
  - **B. Fixed execution slot + copy:** the app always runs from A; B is the download area and
    the bootloader copies B → A. One build, but the copy destroys the running image;
    rollback needs a backup copy or a power-loss-safe swap (complex).
  - **C. Position-independent code (`-fPIE`):** one image runs anywhere, but startup
    code must relocate the GOT and the vector table at run time. Fiddly with GCC + HAL +
    FreeRTOS; missed relocations cause silent jumps into the wrong slot.
- **Choice:** **A**.
- **Reason:** matches the requirement "switch the active slot"; makes rollback trivial;
  addresses are resolved by the linker at build time (no run-time fix-up code to debug).
- **Consequence:** `app/` needs two linker scripts (or one parameterized) and produces
  two images per release; each image must carry/declare its target slot so the bootloader
  can reject an image built for the wrong slot.

## D-008 — Sectors 4 and 5: data storage and reserved staging area (2026-12-01)

- **Choice:** sector 4 (64 KB) = persistent data (config, logs); sector 5 (128 KB) =
  **reserved** as a possible encrypted-download staging area.
- **Reason:** code can only execute from plaintext flash. If the bootloader is the one
  that decrypts (requirement 3), the encrypted package needs a place to land first, and
  sector 5 is the same size as a slot. The final decision (stage + decrypt in the
  bootloader vs. decrypt while receiving) is made in Phase 4.
- **Note:** flash endurance is ~10 k erase cycles per sector, so frequent logging in sector 4
  must batch writes.

## D-009 — Bootloader write protection: verify now, enforce at release (2026-12-04)

- **Mechanism:** option bytes `nWRP[2:0]` = 0 → sectors 0–2 refuse program/erase
  (`WRPERR`); reading and execution are unaffected (RM0383 §3.6). Reversible. Protects
  against software accidents only; a debugger can clear it (attacker model → RDP, Phase 4).
- **Options considered:**
  - **A. Protect now, keep it on:** always protected, but every bootloader reflash in
    Phases 2–4 needs an option-byte session (slow, more chances for mistakes).
  - **B. Enable and verify now, then remove; re-enable for release and Phase 6 tests.**
  - **C. Bootloader sets WRP itself at boot** (`HAL_FLASHEx_OBProgram()`): production
    pattern, but makes development reflashing harder.
- **Choice:** **B** now; **C** as a "release hardening" step at the end of Phase 4.
- **Reason:** the bootloader changes a lot until Phase 4, and nothing writes flash from
  firmware before Phase 2, so the risk during development is low.
- **Never touch:** RDP (level 2 is irreversible) and SPRMOD (turns nWRP into PCROP).

## D-010 — Boot information: image facts vs. device state (2026-12-04)

- **Principle:** anything the bootloader can check by itself is *not* stored as state.
  Image facts are computed on the PC and travel with the image; only what changes on the
  device lives in the metadata sector (the part that is hard to update safely).
- **Image facts (image header):** `magic`, `header_version`, `image_version`,
  `target_slot` (safety check for D-007: refuse an image linked for the other slot),
  `image_size`, `image_crc32` (complete + undamaged ⇒ no "download finished" flag).
- **Device state (metadata):** `active_slot` (last confirmed slot = fallback),
  `pending_slot` (new image awaiting trial, or none), `boot_attempts`, `confirmed`.
- **Trial boot rule:** the **bootloader** increments `boot_attempts` and writes it to
  flash **before** jumping, so an image that crashes immediately is still counted.
  Above the limit → roll back to `active_slot`.
- **Hang detection:** the bootloader starts the IWDG before jumping (cannot be stopped
  once started); the app must refresh it and, after its self-check, write `confirmed`.
- **Rejected:** universal (slot-independent) images, see D-007 (kept option A).
- **Deferred to Phase 4:** anti-rollback (refuse older versions).

## D-011 — Image header location: 0x200 bytes in front of the vector table (2026-12-04)

- **Options considered:**
  - **A. Header first (MCUboot style):** `slot+0x000` header, `slot+0x200` vector table.
  - **B. Header after the vector table:** CRC must skip its own field; tool must patch the
    middle of the binary; awkward for Phase 4 encryption.
  - **C. Trailer at end of slot:** image must be padded to 128 KB or written in two parts.
- **Choice:** **A**, header size fixed at **0x200**.
- **Reason:** the vector table must be aligned to its size rounded up to a power of two
  (102 entries × 4 = 408 → 512 = 0x200, PM0214 §4.4.4); VTOR ignores bits [6:0]. A smaller
  header would put the table off-alignment and the CPU would read the header as vectors.
  The CRC covers one contiguous range (the image after the header). Extends naturally to
  the Phase 4 package (header → encrypted payload → signature).
- **Consequences:** app `FLASH ORIGIN` = slot start + 0x200, `LENGTH` = 128 K − 0x200
  (the app's VTOR code is unchanged because it uses `&g_pfnVectors`); the bootloader jumps
  using the table at `slot_start + 0x200`; images are flashed as a **packaged `.bin`**
  (header + app) produced by a PC tool in `tools/`. Flashing `app.elf` alone leaves the
  header blank → the bootloader correctly rejects it.

---

## Flash memory map

STM32F411RE, 512 KB single-bank flash (sector layout from RM0383 §3.3).

| Sector | Address range             | Size   | Region                          | Decision |
|--------|---------------------------|--------|---------------------------------|----------|
| 0      | 0x0800_0000 – 0x0800_3FFF | 16 KB  | Bootloader                      | D-004    |
| 1      | 0x0800_4000 – 0x0800_7FFF | 16 KB  | Bootloader                      | D-004    |
| 2      | 0x0800_8000 – 0x0800_BFFF | 16 KB  | Bootloader                      | D-004    |
| 3      | 0x0800_C000 – 0x0800_FFFF | 16 KB  | Metadata                        | D-005    |
| 4      | 0x0801_0000 – 0x0801_FFFF | 64 KB  | Persistent data (config/logs)   | D-008    |
| 5      | 0x0802_0000 – 0x0803_FFFF | 128 KB | Reserved: download staging      | D-008    |
| 6      | 0x0804_0000 – 0x0805_FFFF | 128 KB | Slot A                          | D-006    |
| 7      | 0x0806_0000 – 0x0807_FFFF | 128 KB | Slot B                          | D-006    |

```
0x0800_0000 ┌────────────────────────┐
            │ Bootloader (48 KB)     │ sectors 0–2
0x0800_C000 ├────────────────────────┤
            │ Metadata (16 KB)       │ sector 3
0x0801_0000 ├────────────────────────┤
            │ Data (64 KB)           │ sector 4
0x0802_0000 ├────────────────────────┤
            │ Staging (128 KB, rsvd) │ sector 5
0x0804_0000 ├────────────────────────┤
            │ Slot A (128 KB)        │ sector 6
0x0806_0000 ├────────────────────────┤
            │ Slot B (128 KB)        │ sector 7
0x0808_0000 └────────────────────────┘
```
