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
- None.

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

- **Jump sequence** (`bootloader/Core/Src/boot_jump.c`), and why this order:
  1. Read the app's MSP (word 0) and reset vector (word 1) first.
  2. `HAL_RCC_DeInit()`: back to HSI 16 MHz, PLL off. Must run *while SysTick works*
     (it uses `HAL_GetTick()` timeouts). Check `!= HAL_OK`, not `== HAL_TIMEOUT`.
  3. `HAL_DeInit()`: force-reset all bus peripherals.
  4. `__disable_irq()` (PRIMASK = 1), stop SysTick (CTRL/LOAD/VAL) and clear its
     pending bit (`SCB->ICSR = PENDSTCLR`; SysTick is a system exception, not an NVIC IRQ).
  5. Disable and clear pending all NVIC IRQs (`ICER`/`ICPR`, write 1s).
  6. `SCB->VTOR = slot_start` (the table's *location*, not its contents).
  7. `__set_MSP(app_msp)`, then no stack use.
  8. `__enable_irq()`: the CubeMX app never calls it. With PRIMASK = 1, SysTick stays
     pending forever, `HAL_Delay()` never returns, and the LED stays on with no fault.
  9. Call through a function pointer → `blx` keeps the Thumb bit.
- **Address of the table vs. its contents:** `slot_start` = where the table is;
  `app_msp` / `app_entry` = values stored in it.
- **Symbols are per project:** `g_pfnVectors` in the bootloader is the *bootloader's*
  table. The bootloader knows the app only by addresses (`memory_map.h`).
- **`__weak` functions:** HAL ships default (weak) definitions that the linker replaces
  with a strong one if it exists (e.g. `HAL_RCC_DeInit` in `_rcc_ex.c`, UART callbacks).
- **UART TXE vs TC:** TXE = data register empty (byte still shifting out); TC = last bit
  sent. Blocking `HAL_UART_Transmit()` waits for TC, so a jump/deinit after it doesn't cut
  the message. With a too-short timeout it returns `HAL_TIMEOUT` and the tail gets cut.
  Non-blocking (`_IT`/`_DMA`) versions require waiting for TC manually.

- **Flashing two images (step 1.5, verified on the board):** program `.elf` files, not
  `.bin`; the `.elf` carries each section's load address, so no address is typed by hand.
  `STM32_Programmer_CLI -c port=SWD -w <file>.elf -v -rst` erases only the sectors the
  image covers: bootloader → sector 0 (0.37 s), app → sector 6 (~1.1 s, 128 KB erase).
- On the chip: bootloader word 1 = `0x08000A61`, app word 1 = `0x08040901`; both equal
  their `.map` `Reset_Handler` + 1. Addresses move as code grows, which is why the
  bootloader reads the reset vector instead of hard-coding it.
- **Every CubeProgrammer connection resets the MCU** ("Reset mode: Software reset"), so
  each CLI command = one extra boot in the serial log; a connection can cut a message
  mid-transmission (`APP: ruBL: …`). Not a firmware bug.

- **Option bytes (step 1.6, verified):** separate config area loaded at reset, survives
  power cycles (RM0383 §3.6). `nWRP[7:0]` is active-low: protecting sectors 0–2 →
  `0b1111_1000` = `0xF8`. In the CubeProgrammer GUI, ticked = bit 1 = *not* protected.
  With WRP on, erasing or flashing sector 0 fails; slot A still flashes; the bootloader
  still runs (WRP blocks program/erase, not read/execute). Removed again per D-009.
- **Never touch RDP or SPRMOD.** RDP level 2 (`0xCC`) is permanent; going from level 1 back to
  0 mass-erases the chip. SPRMOD = 1 turns nWRP into PCROP.
- CLI: `-ob displ` shows all option bytes with descriptions: the safe way to *read* them.

### Pitfalls
- `-e 0` with protection removed **succeeds and erases the bootloader**; the CLI message
  ("erased successfully, protected sectors are not erased") is easy to misread.
- Both projects have a file called `STM32F411RETX_FLASH.ld`. Check which project an editor
  tab belongs to before editing.

### Open questions
- `BOR_LEV = 0x3` (brown-out reset OFF, factory default): flash writes/erases while the
  supply collapses below ~2.7 V can corrupt data. Evaluate enabling BOR in Phase 6
  (power-loss tests).
