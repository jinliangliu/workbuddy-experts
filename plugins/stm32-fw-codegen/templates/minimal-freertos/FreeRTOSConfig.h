/*
 * minimal-freertos / FreeRTOSConfig.h
 *
 * Minimal static-allocation configuration for STM32G0B1RE (Cortex-M0+).
 * EVIDENCE LEVEL: E1 (static review). NOT compiled / NOT run on hardware.
 *
 * Vendor kernel source is read-only. This file is one of the two places a
 * project is allowed to change (the other is stm32g0xx_hal_conf.h).
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stdint.h>
#include "stm32g0xx.h"

/* ---- Scheduler ---- */
#define configUSE_PREEMPTION              1
#define configCPU_CLOCK_HZ                (SystemCoreClock)
#define configTICK_RATE_HZ                ((TickType_t)1000)
#define configMAX_PRIORITIES              5
#define configMINIMAL_STACK_SIZE          ((uint16_t)96)
#define configMAX_TASK_NAME_LEN           12
#define configUSE_16_BIT_TICKS            0
#define configIDLE_SHOULD_YIELD           1
#define configUSE_TICKLESS_IDLE           0   /* enable only after RTC wake-up is verified */

/* ---- Memory: static only. No heap on this target. ---- */
#define configSUPPORT_STATIC_ALLOCATION   1
#define configSUPPORT_DYNAMIC_ALLOCATION 0
#define configTOTAL_HEAP_SIZE             0
#define configSTACK_DEPTH_TYPE           uint16_t

/* ---- Synchronisation primitives ---- */
#define configUSE_MUTEXES                 0
#define configUSE_COUNTING_SEMAPHORES    0
#define configUSE_BINARY_SEMAPHORES      0   /* queue.c covers the skeleton */
#define configQUEUE_REGISTRY_SIZE         0
#define configUSE_QUEUE_SETS              0
#define configUSE_TIME_SLICING            0

/* ---- Hooks: keep failures observable, never an empty stub ---- */
#define configUSE_IDLE_HOOK               0
#define configUSE_TICK_HOOK               0
#define configUSE_MALLOC_FAILED_HOOK      0
#define configCHECK_FOR_STACK_OVERFLOW    2
#define configUSE_DAEMON_TASK_STARTUP_HOOK 0

/* ---- Cortex-M0+ interrupt priorities ----
 * M0+ implements 2 priority bits. Any ISR that calls a FreeRTOS ...FromISR()
 * API must be at or numerically >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY.
 */
#define configPRIO_BITS                   2
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY       3
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY  2
#define configKERNEL_INTERRUPT_PRIORITY  (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
        (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/* ---- Optional features: off until there is a real consumer ---- */
#define configUSE_TIMERS                  0
#define configUSE_EVENT_GROUPS            0
#define configUSE_TRACE_FACILITY          0
#define configUSE_STATS_FORMATTING_FUNCTIONS 0
#define configGENERATE_RUN_TIME_STATS     0
#define configUSE_CO_ROUTINES             0
#define INCLUDE_vTaskDelayUntil           1
#define INCLUDE_vTaskDelay                0
#define INCLUDE_xTaskGetSchedulerState    1
#define INCLUDE_vTaskSuspend              0
#define INCLUDE_xTaskGetTickCount         1

/* ---- Port interrupt handlers ---- */
#define vPortSVCHandler                   SVC_Handler
#define xPortPendSVHandler                PendSV_Handler
/* SysTick_Handler is defined in main.c: it must clear/route both HAL tick
   and the RTOS tick, and must not call the RTOS handler before the
   scheduler has started. Do NOT also define it in the port here. */

/* ---- Assert: fail loudly, never a silent exit ---- */
void vAssertCalled(const char *file, uint32_t line);
#define configASSERT(x)  do { if ((x) == 0) { vAssertCalled(__FILE__, (uint32_t)__LINE__); } } while (0)

#endif /* FREERTOS_CONFIG_H */
