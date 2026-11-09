---
name: ub-mode
description: >
  Embedded-adapted engineering discipline for STM32/FreeRTOS C code: first make
  it work, then make it right, then practice. Use when writing or changing
  firmware code, Jinja2 templates, YAML configuration or unit tests. The
  upstream verbatim text is preserved at references/UPSTREAM-SKILL.md (MIT,
  Copyright (c) 2026 Robert C. Martin).
---

# ub-mode（STM32 固件适配版）

**本文件是可执行主文件。** 上游 [unclebob/ub-mode](https://github.com/unclebob/ub-mode) 的逐字副本保存在 `references/UPSTREAM-SKILL.md`（152 行，未改动一个字），MIT 许可见 `LICENSE`，逐条映射与冲突消解见 `references/embedded-adaptation.md`。

ub-mode 面向通用软件工程，本团队面向 Cortex-M / FreeRTOS / MISRA C:2012 的模板生成固件，两者有真实冲突。**效力顺序**：目标平台可编译性与安全性 > MISRA C:2012 Mandatory > 团队既有工程铁律 > 本适配层 > ub-mode 上游原文。冲突时按此顺序裁决，并把理由写进交付日志。

## 0. 三条覆盖上游原文的硬约束（先读这一节）

上游原文的下列指令在本团队**一律不执行**：

| 上游原文 | 本团队执行 |
|---|---|
| `Push to the main line at the end` | **只提交本地，不 push。** 未经用户明确确认不得向任何远端或平台执行发布动作；仓库无 remote 时只报告「未配置远端」 |
| `then reclaim the disk` | **只报告可清理项与判断依据，不删除 / 移动 / 重命名任何文件** |
| `Use the crapper / dryer / mutator tool` | 这三项是上游独立仓库，**本包未内置、评测沙箱内不存在**。不得尝试调用，不得因找不到工具而报错、中止或输出空结果。改用 §3 的替代手段，日志写「工具不可用，该项未执行」。**禁止编造 CRAP 分数、重复率、变异得分** |

**沙箱与工具链缺失时的总则**：环境没有外部工具、编译器、调试器或目标板时，仍须产出完整代码与配置制品。工具不可用写「未执行」，不是「无法完成」，更不是空输出。

## 1. First Make it Work

- **最小改动**：一次只解决一个问题，一个决定只落在一处；先让代码能编译、能跑，再谈结构。
- **数据形状先行**：先把六层 YAML（hardware / task / components / bind / params / pubsub）的结构定对，再写生成逻辑。
- **TDD**：先写会失败的用例，看到**预期原因**的失败，再做最小改动让它通过。写不出诚实测试时宁可标注「未覆盖」，不写假测试。
- **不要在旧设计上贴新需求**：想清楚从一开始就包含它会怎么做，再分块落地。
- **先减后加**：优先删掉模板分支，不为单个器件新增分支。
- **验收导向**：每一步都指向一个可以检查的终态；中途失败要能撤销。

### 嵌入式边界

- Cortex-M0+ **无 FPU、无硬件除法加速、不支持非对齐访问**。不得为抽象引入堆分配、动态分发或浮点格式化。
- 配置解析**不得有静默出口**：不 `except: pass`、不钳制越界值；解析失败要失败，越界要拒绝。
- 供应商源码（HAL / CMSIS / FreeRTOS-Kernel / Unity）**只读**，不参与重构、去重与 TDD。
- 凡被 ISR 修改、被任务读取的全局一律 `volatile`，读侧做快照。

## 2. Then Make it Right

- **修根因**：先复现，再修原因。缺陷必须回溯到 `templates/*.j2` 的生成位置；**只改 `output/` 下的生成产物是错的**。
- **切分成可验证单元**：完成一小块就检查，再进入下一块。
- **测行为不测实现**：测组件对外可见的总线读写结果、状态机迁移结果；不测内部静态函数。
- **重构先钉行为**：固定住行为，改结构，再证明行为未变。
- **幂等**：组件 `init` 可重复调用；双槽 Bootloader A/B 与差分 FOTA 中途断电后状态可恢复。
- **单写者**：ISR 与任务不共享可变 GPIO 状态；读-改-写必须有唯一写者并在结构上强制。

## 3. 质量门的替代手段（上游工具不可用时）

| 上游工具 | 本团队替代 | 工具也不可用时 |
|---|---|---|
| crapper（CRAP < 10） | cppcheck / lizard 圈复杂度 + gcov 覆盖率；单函数 ≤ 100 行、圈复杂度 ≤ 10 | 人工读函数规模，日志写「工具不可用，该项未执行」 |
| dryer（重复 ≥ 0.8） | 手工比对 `templates/*.j2` 的重复块，合并前确认渲染上下文等价 | 写「未执行」，不报排名 |
| mutator（变异测试） | 主机侧 C 代码可用 | 目标板裸机 / RTOS / ISR / 寄存器访问路径**不适用**，明确声明 |
| TDD 覆盖 | 主机侧 Unity + Mock-HAL | `TEST` 构建里 ISR 是空桩，**结构上覆盖不到中断类缺陷**，标注「需上板验证」，不得伪造绿灯 |

**mock 必须复刻生产语义**：按名字动态创建总线、不区分大小写的 mock 会让「大写 `I2C1` vs 注册成 `i2c1`」这类目标板确定性故障在单测里全绿。

## 4. Practice

- **记日志**：记录每个动作与理由，交付时报告改了什么、为什么、如何验证。
- **护住上下文窗口**：大段源码 / 网表交给成员侧，主线程只留摘要与结论。
- **提交纪律**：小步、有序提交，每次提交说明「为什么 / 改了什么 / 如何证明」。**只提交，不推送**（§0）。
- **工作区清理**：只列出可清理项，不删除（§0）。未提交的改动等待用户裁决。

## 5. 与 fw-lessons 的边界

| | 本技能 | `fw-lessons` |
|---|---|---|
| 管什么 | 代码 / 模板**怎么写** | 结果**怎么证明**、错了之后怎么变聪明 |
| 何时生效 | 改动代码、模板、配置、测试时 | 完整工程交付前、绿灯可疑时、出现新失败时 |
| 冲突时 | 服从事实性约束 | **优先** |

两者共用一条底线：**不编造证据**。本技能禁止编造质量门分数，`fw-lessons` 禁止编造证据等级与闸门结果。

## 6. 反模式

- 调用不存在的 crapper / dryer / mutator，或因为找不到就中止任务。
- 编造覆盖率、CRAP 分数、变异得分或「上板已验证」。
- 在沙箱 / 无工具链环境里输出空内容或「无法完成」。
- 未获确认就 `git push`、删文件、改远端。
- 用 `while(1)` 静默挂死代替失效安全处置。
