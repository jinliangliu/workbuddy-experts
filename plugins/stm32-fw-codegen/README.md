# STM32 固件代码生成专家团（stm32-fw-codegen）

从需求或原理图网表到可编译的 STM32 + FreeRTOS 固件工程：外设模型、Jinja2 驱动模板、RTOS 与状态机架构、MISRA-C 安全审查、上板 OTA 验证。无附件、单轮、低权限环境下直接产出代码制品。

**面向对象**：嵌入式软件工程师、硬件工程师、固件原型验证与教学场景。

## 类型

Team 型（多角色协作团队）

## 团队构成

| 成员 | Agent ID | 职责 |
|------|----------|------|
| Eva（主理人） | `stm32-fw-codegen-team-lead` | 判型、拆解、编排、裁决与汇编 |
| 文工 | `hw-schematic-analyst` | 网表/BOM 解析、引脚防冲突三层校验、hardware.yaml 草案 |
| 模板匠 | `fw-template-engineer` | 器件模型 YAML、Jinja2 驱动模板、CMake/链接脚本模板、USER CODE 保真 |
| 凯 | `rtos-architect` | FreeRTOS 任务划分、事件队列、状态机 DSL、低功耗策略、初始化排序 |
| 薇拉 | `fw-safety-reviewer` | 失效安全、ISR 并发正确性、时序预算、MISRA C:2012 / C99 审查（P0/P1/P2 分级） |
| 博 | `build-ota-verifier` | arm-none-eabi-gcc 构建、Unity+Mock HAL 单测、SIL、pyOCD 烧录取证、Bootloader A/B 与 FOTA 验证 |

## 领域来源

团队专业设定提炼自开源项目（MIT）：

- **hw2c**：https://github.com/jinliangliu/hw2c —— 从 EDA 设计文件（Netlist/BOM）自动生成可编译嵌入式固件的代码生成平台（六层 YAML、123+ Jinja2 模板、FreeRTOS 组件框架、双槽 Bootloader + 差分 FOTA）
- **hw2c-web**：https://github.com/jinliangliu/hw2c-web —— hw2c 的可视化配置前端（Vue 3 + FastAPI，拖拽任务编排、引脚封装预览、时钟树配置）

## 运行模式（沙箱 / 低权限环境适配）

主理人 MD §0 定义两种模式，按输入与环境自动判定：

| 模式 | 触发条件 | 行为 |
|---|---|---|
| **直答模式（默认）** | 无附件、单轮、协作工具不可用、无工具链 / 调试器、未明确要求完整工程 | 主理人直接产出可编译代码与配置文件；不追问、不等待确认、不启动团队协作、不输出闸门表；缺信息按默认基线取合理值并标注为假设 |
| **完整工程模式** | 用户提供原理图 / 网表文件 + 明确要求完整工程 + 协作工具确实可用 | 走 Phase 0–6 多角色 SOP，执行交付闸门与 E0–E4 证据分级 |

默认基线：`STM32G0B1RE`（Cortex-M0+，512 KB Flash / 144 KB RAM）、`arm-none-eabi-gcc` + CMake ≥ 3.20 + Ninja、`-std=c99 -Wall -Wextra`、FreeRTOS、任务周期 100 ms。

设计理由：评测沙箱权限较低、无附件、单轮判定制品。把「必须先确认」「必须多角色协作」「必须逐条过 30+ 判据」设为无条件前置，会让专家在低权限环境里空转或零输出。**工具链缺失不是不产出的理由** —— 直答模式仍交付完整代码与可粘贴的构建命令，只如实标注「本机未执行编译」。

## 包内参考模板

`templates/minimal-freertos/` 是 `quickPrompts[0]` 的可交付起点，含 `main.c`、`CMakeLists.txt`、`FreeRTOSConfig.h` 与说明。直答模式下直接复用裁剪并**写成实际文件**，不依赖模型从零生成代码。

模板**证据等级 E1（静态核对）**：未在工具链上编译、未上板运行，交付时必须如实标注，不得声称「已验证」。vendor 源码与链接脚本不随包分发，CMake 在缺失时显式 `FATAL_ERROR`。模板已编码调度器启动前初始化排序、静态分配、`vTaskDelayUntil` 相位准确调度、失败可观测与 Cortex-M0+ SCB 寄存器边界。

## 内置技能：ub-mode（工程纪律基线）

本专家团内置 [unclebob/ub-mode](https://github.com/unclebob/ub-mode) —— Robert C. Martin 发布的 agent 技能，用于约束「写代码 / 改代码」时的工程纪律。

- **位置**：`skills/ub-mode/SKILL.md`（可执行适配主文件）；上游逐字副本在 `skills/ub-mode/references/UPSTREAM-SKILL.md`（152 行，未改动一个字）
- **许可证**：MIT，Copyright (c) 2026 Robert C. Martin，全文见 `skills/ub-mode/LICENSE`
- **适配层**：`skills/ub-mode/references/embedded-adaptation.md` —— Cortex-M / MISRA C:2012 环境下的冲突消解
- **生效方式**：`plugin.json` 的 `skills` 声明内置，改动代码 / 模板 / 配置 / 测试时按需调用。**不再做 6 个 Agent 的全局预加载** —— 上游原文含 crapper / dryer / mutator、reclaim disk、push main 等在评测沙箱里不可执行或越权的指令；适配主文件已把三条硬约束前置并给出质量门替代手段

原则主线：First Make it Work → Then Make it Right → Practice（TDD、根因修复、CRAP < 10、去重、变异测试、动作日志、小步提交）。

### 三条覆盖原文的硬约束

| ub-mode 原文 | 本团队 |
|---|---|
| Commit and **Push** | 只提交不推送；未经用户明确确认不得 push |
| Worktree Cleanup / reclaim the disk | 只报告可清理项，不删除任何文件 |
| 使用 crapper / dryer / mutator | 这些是上游独立仓库、本包未内置；不可用时写「未执行」，**禁止编造分数** |

上游质量门工具在本包中由 cppcheck + MISRA + gcov + 圈复杂度检查替代，逐条映射见适配层。

## 内置技能：fw-lessons（事故 → 闸门）

把真实付过代价的失败，变成下次交付前能逐条勾选的闸门。方法借鉴一份工程事故复盘文档的「现象 → 根因 → 处置 → 怎么提前发现」四段式与其判据清单，移植到固件生成链路。

| 文件 | 内容 |
|---|---|
| `skills/fw-lessons/SKILL.md` | 四段式归因法、E0–E4 证据分级、闸门流程、新失败闭环回写、反模式 |
| `skills/fw-lessons/references/LESSONS.md` | 本团队真实事故档案，**按根因归类不按时间**；含「验证类假象」对照表、可复用验证手段、已知欠账、代价盘点 |
| `skills/fw-lessons/references/CRITERIA.md` | 编号判据清单，`Lxx` ↔ `Cxx` 互指，每条对应至少一次事故；附闸门结果表模板 |

**关键机制**

- **证据分级**：E0 推断 / E1 静态 / E2 主机执行 / E3 上板实测 / E4 独立回读。外部执行的返回值不能自证；E3+E4 为 0 时不得写「已上板验证」。
- **验证类假象**（最高优先级知识）：编译通过 ≠ 引脚配置正确、主机单测绿 ≠ 目标板正确、串口有输出 ≠ 调度正确、OTA success ≠ 双槽生效、本地 lint 全绿 ≠ 平台接受。
- **交付闸门**：主理人在 Phase 6 逐条标 PASS / FAIL / N/A；PASS 需证据路径，FAIL 不交付，N/A 进欠账表。已修复项**从欠账表删掉**，不做历史陈列。
- **闭环**：出现清单没拦住的新失败 → 追加 `Lxx` + 新增 `Cxx` + 编号互指。判断闭环是否完成的标准是：下次遇到同类现象，能否在清单里找到一条能提前拦住它的勾选框。

生效方式与 `ub-mode` 相同：`plugin.json` 声明内置、按需调用、不全局预加载。**闸门仅在完整工程模式执行**：无附件 / 单轮 / 低权限沙箱走主理人 MD §0 直答模式，跳过 30+ 条判据表，直接产出代码制品。两者的分工是：**`ub-mode` 管代码怎么写，`fw-lessons` 管结果怎么证明、错了之后团队怎么变聪明**；冲突时以事实性约束优先。

## 作者

jinliang.liu — [GitHub @jinliangliu](https://github.com/jinliangliu)

## 许可证

MIT License，详见 [LICENSE](./LICENSE)。

## 使用示例

- 我有一个 STM32 板子（附原理图/网表），帮我生成一版可编译的 FreeRTOS 固件工程骨架，并把引脚、外设和任务都配置好。
- 帮我为一块新的 SPI Flash（或 IMU、温压传感器）写一套驱动模板 + 器件模型 + 主机侧单元测试，接入代码生成管线。
- 审查这份生成的固件源码：RTOS 任务划分、ISR 共享数据、中断标志清除、失效安全路径与 MISRA C:2012 合规性。

## 头像

头像已自动生成在 `avatars/` 目录下（512×512，均 <500KB）。如需替换为自定义头像，要求：
- 格式：PNG（推荐）或 JPG
- 尺寸：512×512 px
- 大小：单张不超过 500KB

## 安装

将专家包目录放到 WorkBuddy 专家目录下（默认 `~/.workbuddy/plugins/marketplaces/my-experts/plugins/`；若设置了 `WORKBUDDY_CONFIG_DIR`，则在其下）：

```
<WORKBUDDY_CONFIG_DIR>/plugins/marketplaces/my-experts/plugins/stm32-fw-codegen/
```

然后运行注册命令使其可见：

```bash
python3 scripts/register_expert.py <expert-dir>
```

## 打包分享

```bash
python3 scripts/package_expert.py <expert-dir>
```
