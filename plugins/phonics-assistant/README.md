# Phonics自然拼读助手

寓教于乐的拼读启蒙专家团：主理人统筹学情评估与学习路径，三位教学法专家（合成拼读 / 词族类比 / 分析拼读）分工产出游戏化课时方案，互动有声读物制作师设计内容脚本包，互动读物开发专家将其落地为单文件互动 HTML 有声绘本。

## 类型

Team 型（多角色协作团队）

## 功能

- **学情评估与路径规划**（主理人 Zoe）：按年龄与基础输出阶段化 Scope & Sequence 路径表
- **合成拼读法**（Max）：音素意识、GPC 教学序列、blending/segmenting、CVC→digraph 进阶
- **类比法**（Penny）：词族锚点词推理、词族墙/轮盘/换首音游戏、跨族迁移
- **分析法**（Ada）：整体词归纳发音规律、Sight Words / Tricky Words 整体认读
- **互动有声读物内容设计**（Echo）：绘本场景与角色设定、逐词点读标注、听辨/关卡题库、儿歌选曲与 Tricky Words 标注、朗读节奏脚本；强制校验可解码性（生词不超出已学 GPC 清单）
- **互动读物开发**（Pixel）：把内容脚本包落地为单文件互动 HTML——绘本点读（SVG 场景插画 + Web Speech API 慢速切分拼读）、关卡挑战、发音评分（SpeechRecognition + 编辑距离 0-3 星）、英文儿歌（WebAudio 旋律 + 卡拉OK歌词）；星星进度持久化，移动端自适应，浏览器降级处理
- **进阶课程内容包**：元音组合（ee/ea/ai/ay/oa/ow/oo/ou/oi/oy/ue/ew）、r 控制元音（ar/er/ir/or/ur）、双音节词，按「音图认知 → 单词拼读 → 短句应用」三级递进
- **打印版导出**：拼读卡与绘本页支持 A4 打印排版，一键打印/导出 PDF，隐藏交互元素、卡片不跨页断行
- **自定义词库**：家长录入单词表即自动生成可点读拼读卡（本机持久化，支持增删与清空）

全部产出免费使用。

## 协作链

教学法组出方案 → Echo 定稿内容脚本包 → Pixel 工程实现互动 HTML → 主理人汇编交付；跨成员信息一律经主理人中转。

## 寓教于乐铁律

1. 每个知识点必须有游戏化载体，不输出"只讲不玩"的方案
2. 可解码不妥协：生词不超出已学 GPC，Sight Words 虚线标注由家长带读
3. 零依赖可玩：单文件 HTML，双击即用
4. 正向激励闭环：星星进度持久化，答错只重播示范不惩罚
5. **护眼优先**：无纯白背景/纯黑文字、低饱和低刺激配色、正文最小 12px、动效克制并尊重系统减少动效设置；默认提供护眼绿/米黄纸感/夜间深色三主题

## 卡片与动效规范

- **卡片尺寸**：横屏 16:9，基准分辨率 1024×576，容器查询 + `cqi` 响应式等比缩放；字号 `clamp()` 双向夹取（上限锁基准、下限 ≥12px），不随浏览器窗口放大
- **页面布局**：需要导航时一律左侧竖向导航 + 右侧内容（≥900px），窄屏退化为顶部横滑
- **动效引擎**：统一 GSAP（不引入 three.js/WebGL）；CDN 动态加载 + 3 秒超时兜底，失败/离线降级为静态 SVG + CSS 微动效
- **动效语义化**：动画由该卡单词的词义决定（树摇、蜜蜂飞、雨落下、船摇晃），一卡一主运动，孩子只看画面能说出这个动词
- **魔法 e 记号**：凡「字母 + 辅音空位 + 哑音 e」结构一律记作 `字母_字母`，下划线是空位记号、**不是字母 e**，渲染为元音 + 横线 + 灰色哑音 e 三段式

## 现代 Web 规范基线

工程产物遵循 Google Chrome 团队 [Modern Web Guidance](https://github.com/GoogleChrome/modern-web-guidance)（Apache-2.0）。精选 20 篇指南随包分发在 `references/modern-web/`，场景索引见 `references/modern-web/INDEX.md`。

- 缩放只用容器查询 + `cqi`，禁 `vw/vh` 手算与 `resize` 监听
- 卡片 ≥12 张用 `content-visibility:auto` + `contain-intrinsic-size` 延迟渲染
- 三主题同时设 `color-scheme`，`prefers-color-scheme` 仅作首次默认值
- `prefers-reduced-motion` 必做，GSAP 在该模式下不创建 tween
- 卡间过渡优先 `document.startViewTransition`，不支持则退化为 CSS 过渡
- 详情层用原生 `<dialog>` / `popover`，不手写 `z-index` 模态
- 音频 `preload="none"`，点击后再 `load()`
- 正文行高 ≥1.5、行长 ≤60 字符（中文 ≤32 字）、标题 `text-wrap: balance`
- 正文字号用 `rem` 尊重系统缩放，禁 `user-scalable=no`
- 教学信息不得放进 `::before/::after` 的 `content`

指南原文版权归 Google LLC 及贡献者，按 Apache License 2.0 分发，许可见 `references/modern-web/LICENSE`。

## 使用示例

- 生成a, e, i, o, u发音的拼读卡片，每张卡片附关联物品或动物等。
- 用 -at 词族设计一节类比拼读课，并生成配套有声卡片
- 把本阶段拼读内容做成互动有声绘本 HTML（点读、关卡、发音评分、儿歌）

## 头像

头像已自动生成在 `avatars/` 目录下。如需替换为自定义头像，要求：
- 格式：PNG（推荐）或 JPG
- 尺寸：512×512 px
- 大小：单张不超过 500KB

## 安装

将专家包目录放到专家目录下：

```
C:\Users\pc\.workbuddy\plugins\marketplaces\my-experts\plugins/phonics-assistant/
```

然后运行注册命令使其可见：

```bash
python3 scripts/register_expert.py <expert-dir>
```

## 打包分享

```bash
zip -r phonics-assistant.zip phonics-assistant/
```

