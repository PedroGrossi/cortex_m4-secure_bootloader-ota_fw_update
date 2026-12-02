/**
 * @file    boot_jump.h
 * @brief   Check an application image and hand control over to it.
 */
#ifndef BOOT_JUMP_H
#define BOOT_JUMP_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief  Basic sanity check of the vector table at the start of a slot.
 *         (Not a security check: CRC comes in Phase 2, signatures in Phase 4.)
 * @param  slot_start  first address of the slot (where the app's vector table is)
 * @return true if the initial MSP and reset vector look plausible
 */
bool boot_is_app_plausible(uint32_t slot_start);

/**
 * @brief  Put the MCU back into a reset-like state and jump to the app.
 * @param  slot_start  first address of the slot holding the app
 * @note   Does not return.
 */
void boot_jump_to_app(uint32_t slot_start);

#endif /* BOOT_JUMP_H */
