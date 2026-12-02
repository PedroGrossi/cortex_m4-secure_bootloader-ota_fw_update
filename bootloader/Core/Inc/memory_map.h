/**
 * @file    memory_map.h
 * @brief   Flash and RAM layout of the STM32F411RE, as seen by the bootloader.
 *
 * This is the C version of the memory map in docs/decisions.md (D-003..D-008).
 * If you change an address here, change the table in decisions.md and the
 * matching linker script too.
 *
 * Sector layout: RM0383 §3.3, Table 5.
 */
#ifndef MEMORY_MAP_H
#define MEMORY_MAP_H

/* ---- RAM ------------------------------------------------------------------ */
#define RAM_START             0x20000000UL
#define RAM_SIZE              (128UL * 1024UL)
#define RAM_END               (RAM_START + RAM_SIZE)    /* one past the last byte */

/* ---- Flash regions -------------------------------------------------------- */
#define BOOTLOADER_START      0x08000000UL              /* sectors 0-2, 48 KB  */
#define BOOTLOADER_SIZE       (48UL * 1024UL)

#define METADATA_START        0x0800C000UL              /* sector 3, 16 KB     */
#define METADATA_SIZE         (16UL * 1024UL)

#define DATA_START            0x08010000UL              /* sector 4, 64 KB     */
#define DATA_SIZE             (64UL * 1024UL)

#define STAGING_START         0x08020000UL              /* sector 5, 128 KB    */
#define STAGING_SIZE          (128UL * 1024UL)

#define SLOT_A_START          0x08040000UL              /* sector 6, 128 KB    */
#define SLOT_B_START          0x08060000UL              /* sector 7, 128 KB    */
#define SLOT_SIZE             (128UL * 1024UL)

#endif /* MEMORY_MAP_H */
