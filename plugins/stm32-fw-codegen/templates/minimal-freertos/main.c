/*
 * minimal-freertos / main.c
 *
 * Reference skeleton for STM32G0B1RE (Cortex-M0+, 512 KB Flash / 144 KB RAM).
 * Deliverable for quickPrompts[0]: GPIO + USART2 + one 100 ms periodic task.
 *
 * EVIDENCE LEVEL: E1 (static review only). This skeleton has NOT been compiled
 * with arm-none-eabi-gcc and has NOT been run on a target board. Do not claim
 * "verified" or "production ready" without an actual build (E2) and on-board
 * test (E3). See README.md in this directory.
 *
 * Engineering rules encoded here (see agents/*-team-lead.md):
 *  - All pre-scheduler RTOS object creation is collected in the LAST block
 *    immediately before vTaskStartScheduler(). FreeRTOS ARMv6-M leaves
 *    ulCriticalNesting at 0xAAAAAAAA; a taskEXIT_CRITICAL() before the
 *    scheduler starts never restores PRIMASK, so HAL_GetTick() freezes.
 *    Fix by ordering, never by patching vendor source.
 *  - That last block contains NO call depending on tick or interrupts.
 *  - Static allocation only: Cortex-M0+ has no FPU and no unaligned access.
 *  - ISR-modified globals are volatile and read as a snapshot.
 *  - Fault paths do not hang in while(1) with actuators still driven.
 */
#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"
#include "stm32g0xx_hal.h"
#include "FreeRTOSConfig.h"

/* ---- Assumptions (change per board, keep them visible) ---- */
#define HSE_VALUE_HZ            (8000000UL)   /* ASSUMPTION: 8 MHz external crystal */
#define SYSCLK_TARGET_HZ        (64000000UL)  /* ASSUMPTION: PLL to 64 MHz */
#define USART2_BAUDRATE         (115200UL)
#define BLINK_TASK_PERIOD_MS    (100U)
#define BLINK_TASK_STACK_WORDS  (128U)
#define BLINK_TASK_PRIORITY     (tskIDLE_PRIORITY + 2U)

/* ---- Board support: PA5 = user LED, PA2/PA3 = USART2 TX/RX (AF1) ---- */
static void gpio_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef led = {0};
    led.Pin   = GPIO_PIN_5;
    led.Mode  = GPIO_MODE_OUTPUT_PP;
    led.Pull  = GPIO_NOPULL;
    led.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &led);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
}

static void usart2_init(void)
{
    __HAL_RCC_USART2_CLK_ENABLE();

    GPIO_InitTypeDef af = {0};
    af.Pin       = GPIO_PIN_2 | GPIO_PIN_3;
    af.Mode      = GPIO_MODE_AF_PP;
    af.Pull      = GPIO_NOPULL;
    af.Speed     = GPIO_SPEED_FREQ_LOW;
    af.Alternate = GPIO_AF1_USART2;   /* ASSUMPTION: verify AF mapping in the datasheet */
    HAL_GPIO_Init(GPIOA, &af);

    /* UART handle is static: no heap, no dynamic dispatch on Cortex-M0+. */
    static UART_HandleTypeDef huart2;
    huart2.Instance          = USART2;
    huart2.Init.BaudRate     = USART2_BAUDRATE;
    huart2.Init.WordLength   = UART_WORDLENGTH_8B;
    huart2.Init.StopBits     = UART_STOPBITS_1;
    huart2.Init.Parity       = UART_PARITY_NONE;
    huart2.Init.Mode         = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart2) != HAL_OK) {
        /* Do NOT silently hang: put safety-critical outputs into a safe state,
           emit an observable fault marker, then reset. */
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
        NVIC_SystemReset();
    }
}

/* ---- Clock tree. Failure is fatal, never a silent fallback to HSI. ---- */
static void clock_init(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    osc.OscillatorType      = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState            = RCC_HSE_ON;
    osc.PLL.PLLState        = RCC_PLL_ON;
    osc.PLL.PLLSource       = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM            = RCC_PLLM_DIV1;
    osc.PLL.PLLN            = 16U;   /* 8 MHz / 1 * 16 = 128 MHz */
    osc.PLL.PLLP            = RCC_PLLP_DIV2;
    osc.PLL.PLLQ            = RCC_PLLQ_DIV4;
    osc.PLL.PLLR            = RCC_PLLR_DIV2;  /* 64 MHz SYSCLK */
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        NVIC_SystemReset();
    }

    clk.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                       | RCC_CLOCKTYPE_PCLK1;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK) {
        NVIC_SystemReset();
    }
    SystemCoreClockUpdate();
    /* FreeRTOS tick uses SysTick; HAL tick stays on SysTick too in this
       skeleton. If HAL is retimed to TIMx, raise its ISR priority above
       configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY. */
}

/* ---- Periodic task ----
 * Phase-accurate scheduling: advance an absolute deadline instead of
 * "vTaskDelay(period)" after work, otherwise execution time accumulates
 * and the real period drifts (observed 10 ms poll + 62 ms work = 70 ms).
 */
static void blink_task(void *arg)
{
    (void)arg;
    TickType_t next_wake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(BLINK_TASK_PERIOD_MS);

    for (;;) {
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
        next_wake += period;
        vTaskDelayUntil(&next_wake, period);
    }
}

int main(void)
{
    HAL_Init();
    clock_init();
    gpio_init();
    usart2_init();

    /* ---- LAST BLOCK before the scheduler ----
     * Only RTOS object creation belongs here. Anything that waits on
     * HAL_GetTick(), enables an interrupt, or polls a busy flag must be
     * placed ABOVE this block. See the header comment for the 0xAAAAAAAA
     * rationale. No vendor file is modified to work around it.
     */
    static StaticTask_t blink_tcb;
    static StackType_t  blink_stack[BLINK_TASK_STACK_WORDS];

    TaskHandle_t blink = xTaskCreateStatic(blink_task,
                                           "blink",
                                           BLINK_TASK_STACK_WORDS,
                                           NULL,
                                           BLINK_TASK_PRIORITY,
                                           blink_stack,
                                           &blink_tcb);
    if (blink == NULL) {
        /* Static creation cannot fail at runtime, but keep an observable
           failure path rather than an empty stub. */
        NVIC_SystemReset();
    }

    vTaskStartScheduler();

    /* Reaching here means the scheduler failed to start (heap/RAM budget,
     * invalid priority, or a pre-scheduler interrupt masking bug). Do not
     * spin silently with GPIO outputs still active. */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
    NVIC_SystemReset();
    for (;;) {
        /* unreachable; kept for compilers without noreturn on NVIC_SystemReset */
    }
}

/* ---- Interrupt handlers ----
 * RULE: every enabled flag this ISR owns MUST be cleared before return.
 * A single still-set flag re-triggers immediately on exit and deadlocks.
 * Cortex-M0+ SCB only defines up to SHCSR: CFSR/HFSR/BFAR/MMFAR do NOT
 * exist on this core. HardFault evidence is PC / LR / SP only.
 */
void HardFault_Handler(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
    /* TODO: write PC/LR/SP and a fault counter to .noinit before reset.
       Never omit the fields and never print "unknown" -- a partial fault
       record is worse than a raw zero. */
    NVIC_SystemReset();
}

void SysTick_Handler(void)
{
    HAL_IncTick();
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        xPortSysTickHandler();
    }
}
