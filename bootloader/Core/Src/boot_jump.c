/**
 * @file    boot_jump.c
 * @brief   Check an application image and hand control over to it.
 *
 * An application image starts with its vector table (see Phase 0 notes):
 *   word 0 (slot_start + 0) = initial MSP    (top of the app's stack)
 *   word 1 (slot_start + 4) = Reset_Handler  (address with bit 0 = 1, Thumb)
 *
 * The bootloader does by hand what the hardware does at reset:
 * load MSP from word 0, then branch to the address in word 1.
 */
#include "boot_jump.h"
#include "memory_map.h"
#include "stm32f4xx_hal.h"
#include "main.h"

/* A pointer to a function that takes nothing and returns nothing:
 * the shape of Reset_Handler. Calling it compiles to a BLX instruction,
 * which uses bit 0 of the address to stay in Thumb state. */
typedef void (*app_entry_t)(void);

bool boot_is_app_plausible(uint32_t slot_start)
{
    uint32_t app_msp   = *(volatile uint32_t *)(slot_start + 0U);
    uint32_t app_reset = *(volatile uint32_t *)(slot_start + 4U);

    bool msp_in_ram = (app_msp > RAM_START) && (app_msp <= RAM_END);

    /* Reset vector must point to code inside this slot and have the Thumb bit set.
     * An erased slot (0xFFFFFFFF) fails the range check. */
    bool reset_vector_ok = (app_reset > slot_start) &&
                           (app_reset < slot_start + SLOT_SIZE) &&
                           ((app_reset & 1U) != 0U);

    return msp_in_ram && reset_vector_ok;
}

void boot_jump_to_app(uint32_t slot_start)
{
    /* Read both words first, while we are still in a normal state. */
    uint32_t    app_msp   = *(volatile uint32_t *)(slot_start + 0U);
    app_entry_t app_entry = (app_entry_t)(*(volatile uint32_t *)(slot_start + 4U));

    /* Clocks back to reset state (HSI 16 MHz, PLL off): the app's SystemClock_Config
     * cannot reconfigure the PLL while it is the system clock. Needs SysTick running. */

    if (HAL_RCC_DeInit() != HAL_OK)
    {
    	Error_Handler();
    }

    /* Reset all peripherals so the app starts from their reset state */

    HAL_DeInit();

    /* Disable IRQ so is a safe jump to app */

    __disable_irq();

    /* Stop and clear Systick */

    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;   // Clear a pending SysTick (PM0214 §4.3.3)
    SysTick->CTRL = 0;  // Disable counter and interrupt
    SysTick->LOAD = 0;  // Clear reload value
    SysTick->VAL  = 0;  // Clear current counter value

    /* Clear NVIC registers so none pending interruption disturb app */

    for (uint8_t i = 0; i < sizeof(NVIC->ICER) / sizeof(NVIC->ICER[0]); i++)
    {
    	NVIC->ICER[i] = 0xFFFFFFFF;
    	NVIC->ICPR[i] = 0xFFFFFFFF;
    }

    /* Point exceptions at the app's table (defensive: the app sets VTOR itself too) */

    SCB->VTOR = slot_start;
    __DSB();

    /* Give the app the stack it was linked with (word 0). No stack use after this line */

    __set_MSP(app_msp);

    /* Safe: all NVIC IRQs and SysTick are disabled and nothing is pending.
     * After a real reset PRIMASK = 0, and the CubeMX app never calls __enable_irq() */
    __enable_irq();

    app_entry();      /* branch to the app's Reset_Handler: never returns */

    /* Should never get here. */
    while (1) { }
}
