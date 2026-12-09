# 现代 Web 规范索引（Modern Web Guidance 精选快照）

本目录是 Google Chrome 团队 **Modern Web Guidance** 技能包的精选子集，供本专家团在产出 HTML 时查阅，避免沿用训练数据里的遗留写法。

## 出处与许可

- 上游仓库：<https://github.com/GoogleChrome/modern-web-guidance>
- 上游许可：**Apache License 2.0**（全文见同目录 `LICENSE`）
- 快照日期：2026-11-30（上游 `main` 分支；上游自述版本 `2026_11_26-0b45137d`）
- 上游规模：239 篇指南；本目录精选 **20 篇**，仅保留与"单文件互动 HTML 卡片 / 有声绘本 / 打印导出"直接相关的条目
- 改动说明：正文本文件为原文照录，未改写；仅做了目录归类与本节索引。原文为英文，直接阅读即可。

## 查阅规则

1. **动手前先查**：涉及布局与缩放、批量渲染、主题、弹窗、卡间过渡、音视频与 TTS、打印时，先读本索引指向的指南，再写代码。
2. **包内规范优先**：本目录只补现代写法与平台能力；与本专家 MD 中的既有规范（护眼、16:9/1024×576、GSAP 三段降级、语义化动效）冲突时，**以专家 MD 为准**。
3. **不得引入依赖**：指南里的示例若需要三方库或构建工具，一律不采纳——产物必须是零依赖单文件 HTML。
4. **只读不改**：本目录是快照，不要就地改写上游原文；团队沉淀请写回各自 agent MD。
5. **需要更新条目时**（有网、Node ≥ 22）：

   ```sh
   npx -y modern-web-guidance@latest search "<2-5 词英文动作短语>"
   npx -y modern-web-guidance@latest retrieve "<id>"
   ```

   离线或命令失败时只用本目录快照，不得因此阻塞交付。

## 场景索引

| 触发场景 | 篇目 |
|---|---|
| 卡片按容器宽度缩放、字号随卡片变化 | `css/size-aware-styling.md`、`css/fluid-scaling.md` |
| 栅格、对齐、层叠上下文、间距体系 | `css/css-layout.md` |
| 动画只动一部分（避免整体 transform 被覆盖） | `css/individual-transform-properties.md` |
| 高度由内容决定的展开/收起动画 | `css/animate-to-intrinsic-sizes.md` |
| 溢出裁剪、滚动遮罩、圆角裁切 | `css/overflow-clipping-control.md` |
| 卡片数量多、首屏要快 | `performance/defer-rendering-heavy-content.md` |
| 主线程卡顿、渲染与音频争抢 | `performance/break-up-long-tasks.md` |
| 点读音频、TTS、儿歌 | `performance/lazy-load-video-and-audio.md` |
| 三主题切换（护眼绿 / 纸感 / 夜间） | `visual-design/dark-mode.md`、`visual-design/contrast-color.md` |
| 正文与标题排版、行长、数字对齐 | `visual-design/typography.md`、`visual-design/improve-text-layout-and-legibility.md` |
| 动效强度、减少动效、透明度偏好 | `ui-behaviors/motion.md` |
| 卡片/页面之间的切换过渡 | `ui-behaviors/same-document-transitions.md` |
| 卡片组件本身的结构与交互 | `ui-components/card.md` |
| 详情层、词义弹窗、设置面板 | `ui-components/dialog.md` |
| 键盘操作、焦点管理、读屏支持 | `accessibility/accessibility.md` |
| 家长调大系统字号 | `accessibility/respect-os-text-scale.md` |
| 伪元素生成的内容与读屏 | `accessibility/accessible-generated-content.md` |

## 本专家团已采纳的硬约束（源自上表）

1. 尺寸缩放只用容器查询 + `cqi`，禁用 `vw/vh` 手算与 `window.resize` 监听。
2. 卡片 ≥12 张时用 `content-visibility:auto` + `contain-intrinsic-size`（按 16:9 写占位）。
3. 三主题同时设 `color-scheme`；`prefers-color-scheme` 仅作首次默认值。
4. `prefers-reduced-motion` 必做；GSAP 在该模式下不创建任何 tween。
5. 卡间过渡优先 `document.startViewTransition`，不支持则退化为 CSS 过渡。
6. 详情层用原生 `<dialog>` / `popover`，不手写 `z-index` 模态与焦点循环。
7. 音频 `preload="none"`，点击后再 `load()`。
8. 正文 `line-height ≥1.5`、行长 ≤60 字符（中文 ≤32 字）、标题 `text-wrap: balance`。
9. 正文字号用 `rem` 并尊重系统缩放；禁 `user-scalable=no`。
10. 教学信息不得放进 `::before/::after` 的 `content`。
