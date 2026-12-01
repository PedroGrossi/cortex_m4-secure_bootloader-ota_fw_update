# Learning Notes

One section per phase: concepts learned, pitfalls hit, open questions.

---

## Phase 0 — Setup

### Concepts
- What belongs in version control for a CubeIDE project: sources and project definition
  (`.ioc`, `.project`, `.cproject`), never build output or workspace state (`.metadata/`).

- **Reset sequence (Cortex-M4):** the CPU reads two words from the start of boot memory
  (`0x0800_0000` with BOOT0 = 0):
  - word 0 → initial **MSP** = `_estack` = `ORIGIN(RAM) + LENGTH(RAM)` = `0x2002_0000`.
    The stack is *full-descending* (decrement, then write), so the first push lands at
    `0x2001_FFFC`. The stack grows down toward `.bss`/heap, so an overflow silently
    corrupts globals.
  - word 1 → **reset vector** = `0x0800_08A5`, while `Reset_Handler` is at `0x0800_08A4`
    in the `.map`.
- **Thumb bit:** bit 0 of any branch target / vector is copied into **EPSR.T**, not used
  as an address. Cortex-M only executes Thumb, so it must be 1; with 0 the CPU raises a
  UsageFault (INVSTATE) → HardFault. The toolchain sets it automatically for
  `%function` symbols. (PM0214 §2.1.3, §2.3.4.) → In Phase 1, never mask it off when
  jumping to the app.
- **Little-endian:** the memory view shows `A5 08 00 08` at `0x0800_0004`, which is the word
  `0x0800_08A5`. Thumb-2 code is made of little-endian halfwords: `DF F8 34 D0` →
  `0xF8DF 0xD034` = `LDR.W SP, [PC, #0x34]` = `ldr sp, =_estack`.
- **Why `Reset_Handler` reloads SP** even though hardware already did: when something
  enters it without a real reset (a debugger, or our bootloader jumping to the app), SP
  may hold anything.
- **Where to look:** the `.map` file shows *where* sections and symbols are placed
  (`.isr_vector` at `0x0800_0000`, size `0x198` = 16 system + 86 IRQ vectors). The
  *contents* come from the chip's memory (debugger Memory view / STM32CubeProgrammer).

- **Flash program vs. erase:** programming only turns bits 1 → 0; getting back to `0xFF`
  needs a sector erase (RM0383 §3.5). Erase granularity drives the whole memory map: one
  region per sector. A 128 KB erase takes ~1 s (seconds worst case), a real window for
  power loss.
- **Flash is non-volatile, RAM is volatile.** "Storage in flash" = persistent data, with
  limited endurance (~10 k erase cycles per sector).
- **Images are linked for one address:** the vector table, function pointers and constant
  addresses are absolute. The same `.bin` cannot run from both slots → two builds per
  release (D-007). Position-independent code would move that problem from the linker
  (build time) to our own startup code (run time).

### Pitfalls
- **CubeMX USER CODE blocks:** code written outside `/* USER CODE BEGIN x */ ... END x */`
  is deleted when code is regenerated from the `.ioc`. The initial blink code was placed
  between `USER CODE END WHILE` and `USER CODE BEGIN 3`, which is outside a block.

### Open questions
- _(add here)_

---

## Phase 1 — Basic bootloader + jump to app

### Concepts
- **Linker `MEMORY` regions enforce the memory map.** With the bootloader's `FLASH`
  set to 48 K (sectors 0–2), growing past it fails the build (`region 'FLASH'
  overflowed`). A too-large `LENGTH` (e.g. 64 K) would hide the overflow: the build
  succeeds and the first metadata erase silently destroys bootloader code.

- **Changing `ORIGIN` shifts every address:** linking the app at `0x0804_0000` moved
  `.isr_vector` and `Reset_Handler` by exactly `0x40000`; the code itself is identical.
  Add a new `MEMORY` region and nothing moves, because `SECTIONS` places everything `>FLASH`.
- **VTOR** (`SCB->VTOR`, `0xE000_ED08`, PM0214 §4.4.4) = base of the vector table used for
  every exception (handler fetched from `VTOR + 4 × exception number`). Reset value
  `0x0000_0000` → aliased to `0x0800_0000` = the **bootloader's** table. A jump is not a
  reset: VTOR keeps its value until code changes it.
- Without relocation, app interrupts run the bootloader's handlers (SysTick → bootloader's
  `uwTick`). Here both `uwTick` happened to be at `0x2000_0070`, so it would have *seemed* to
  work: a latent bug that appears when either image's RAM layout changes.
- **Fix used (option C):** `SCB->VTOR = (uint32_t)&g_pfnVectors; __DSB();` in
  `USER CODE BEGIN 1`, before `HAL_Init()`. The address comes from the linker (literal
  `0x08040000` in the disassembly), so slot A/B builds stay correct automatically.
  `extern uint32_t g_pfnVectors[];` makes the assembly symbol visible to C.
- **VTOR must be set before the first interrupt is enabled.** `HAL_Init()` starts
  SysTick (`HAL_InitTick`); `SystemClock_Config()` timeouts depend on `uwTick`.
- **`__DSB()`** ensures the VTOR write completes before anything that depends on it.

### Pitfalls
- Both projects have a file called `STM32F411RETX_FLASH.ld`. Check which project an editor
  tab belongs to before editing.

### Open questions
- _(add here)_
