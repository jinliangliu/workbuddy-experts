# minimal-freertos 参考骨架

对应 `quickPrompts[0]`：STM32G0B1RE + GPIO + USART2 + 一个 100 ms 周期任务。

**证据等级：E1（静态核对）。本骨架未在本机用 `arm-none-eabi-gcc` 编译过，也未上板运行。**
不得据此声称「已验证」「可量产」。交付时按 `fw-lessons` 标注 E0/E1，并把编译与上板验证列为未验证项。

## 文件

| 文件 | 内容 |
|---|---|
| `main.c` | 时钟树、GPIO/USART2 初始化、静态创建 100 ms 任务、`vTaskDelayUntil` 相位准确调度、HardFault/SysTick 处理 |
| `CMakeLists.txt` | 交叉编译配置；vendor 源码路径由变量注入，缺失时**显式失败**，不静默兜底 |
| `FreeRTOSConfig.h` | Cortex-M0+ 最小静态分配配置；只改配置文件，不改 vendor 内核 |

## 刻意编码进去的工程铁律

1. **调度器启动前排序**：FreeRTOS ARMv6-M 把 `ulCriticalNesting` 留在 `0xAAAAAAAA`，启动前第一次 `taskEXIT_CRITICAL()` 不会恢复 PRIMASK，中断一直被屏蔽、`HAL_GetTick()` 冻结。解法是把所有 RTOS 对象创建收敛到紧邻 `vTaskStartScheduler()` 的最后一个块，且该块内**没有任何依赖 tick / 中断的调用**。排序修复，不打补丁、不改 vendor 源码。
2. **无堆、无动态分发**：`configSUPPORT_DYNAMIC_ALLOCATION 0`，`xTaskCreateStatic`。Cortex-M0+ 无 FPU、不支持非对齐访问。
3. **相位准确**：`vTaskDelayUntil` 累加绝对截止时刻，不用 `vTaskDelay` 让执行时间漂进周期。
4. **失败可观测**：初始化失败走「输出置失效安全态 → 复位」，不 `while(1)` 静默挂死；`configASSERT` 有实体，不用空桩。
5. **ISR 全清标志**：任何已使能但未清除的标志都会让中断退出即重入。Cortex-M0+ 的 SCB 只定义到 `SHCSR`，**没有** CFSR/HFSR/BFAR/MMFAR，故障证据只能取 PC/LR/SP。

## 明确假设（换板时必须核对）

- 8 MHz HSE、PLL 到 64 MHz SYSCLK
- PA5 = 用户 LED；PA2/PA3 = USART2 TX/RX，AF1
- FLASH 512 KB / RAM 144 KB，链接脚本 `STM32G0B1RE_FLASH.ld` 由使用方提供

## 构建（需在装有工具链的环境执行）

```bash
cmake -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=toolchain.cmake \
  -DSTM32CUBEG0_DIR=<STM32CubeG0 路径> \
  -DFREERTOS_KERNEL_DIR=<FreeRTOS-Kernel 路径>
cmake --build build
arm-none-eabi-size build/minimal_freertos.elf
```

`toolchain.cmake` 与链接脚本**不在本包内**（board-specific）。缺文件时 CMake 会 `FATAL_ERROR` 并给出原因 —— 这是刻意的，不做静默兜底。

## 使用方式

直答模式（主理人 MD §0）下，把本目录作为交付起点：按请求裁剪后**写成实际文件**交付，而不是在对话里描述将要写什么。不要把它当作「已验证可编译工程」直接宣告完成。
