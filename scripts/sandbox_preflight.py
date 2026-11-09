#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""沙箱预检：在提交开放平台之前，模拟评测环境的低权限约束做静态自检。

背景（事故 L15）：WorkBuddy 专家上架的沙箱评测权限较低、无附件、单轮判定、
看的是「有没有可验收的制品」。本地 validate / lint 全绿与人工试用都跑在
「条件齐备」路径上，检查不出「条件缺失时零产出」这一类失败。本脚本把会
导致零产出的结构逐条显式化，对应 fw-lessons 判据 C51–C54。

用法：
    python scripts/sandbox_preflight.py                      # 检查仓库内 plugins/stm32-fw-codegen
    python scripts/sandbox_preflight.py --expert <dir>       # 检查指定专家包目录
    python scripts/sandbox_preflight.py --zip <file.zip>     # 追加解压回读校验

退出码：0 = 全部 PASS；1 = 存在 FAIL；2 = 路径/参数错误。
"""

from __future__ import annotations

import argparse
import json
import re
import sys
import zipfile
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
DEFAULT_EXPERT = REPO_ROOT / "plugins" / "stm32-fw-codegen"

# 依赖附件或上一轮上下文的措辞。评测沙箱里这些都不存在。
DEPENDENCY_WORDS = (
    "附图", "附件", "附原理图", "附网表", "这份", "上面", "如前", "前述",
    "前面提到", "上传的", "刚才那段", "attached", "above", "as mentioned",
)
# 能直接验收的交付物措辞。
DELIVERABLE_WORDS = (
    "代码", "工程", "驱动", "配置", "片段", "文件", "实现", "CMake", "main.c",
    "code", "driver", "project", "snippet", "file",
)

results: list[tuple[str, str, bool, str]] = []


def record(cid: str, name: str, ok: bool, detail: str = "") -> None:
    results.append((cid, name, bool(ok), detail))


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def main() -> int:
    ap = argparse.ArgumentParser(description="WorkBuddy 专家包沙箱预检")
    ap.add_argument("--expert", type=Path, default=DEFAULT_EXPERT, help="专家包目录")
    ap.add_argument("--zip", type=Path, default=None, help="追加校验的发布 zip")
    args = ap.parse_args()

    expert: Path = args.expert.resolve()
    pj_path = expert / ".codebuddy-plugin" / "plugin.json"
    if not pj_path.is_file():
        print(f"[错误] 找不到 {pj_path}", file=sys.stderr)
        return 2
    pj = json.loads(read(pj_path))
    agents_dir = expert / "agents"
    lead_name = pj.get("agentName", "")
    lead_path = agents_dir / f"{lead_name}.md"
    if not lead_path.is_file():
        print(f"[错误] 找不到主理人 {lead_path}", file=sys.stderr)
        return 2
    lead = read(lead_path)
    agent_files = sorted(agents_dir.glob("*.md"))

    # ---- P01 / P02 入口自足性（C52）----
    prompts = pj.get("quickPrompts", [])
    dip = pj.get("defaultInitPrompt", {})
    record("P01", "quickPrompts 恰好 3 条", len(prompts) == 3, f"count={len(prompts)}")
    bad_dep, bad_out = [], []
    for i, q in enumerate(prompts):
        zh = q.get("zh", "")
        if any(w in zh for w in DEPENDENCY_WORDS):
            bad_dep.append(f"#{i + 1}")
        if not any(w in zh for w in DELIVERABLE_WORDS):
            bad_out.append(f"#{i + 1}")
    record("P02", "入口提示词不依赖附件/上下文", not bad_dep, "依赖词命中: " + (",".join(bad_dep) or "无"))
    record("P03", "入口提示词都指向可验收制品", not bad_out, "无交付物措辞: " + (",".join(bad_out) or "无"))
    record("P04", "defaultInitPrompt == quickPrompts[0]", dip == prompts[0] if prompts else False)

    # ---- P05–P08 降级路径（C51）----
    has_s0 = "## §0 响应模式判定" in lead
    s0_pos = lead.find("## §0 响应模式判定")
    sop_pos = lead.find("## 标准工作流程")
    record("P05", "§0 直答模式存在且先于 SOP", has_s0 and 0 <= s0_pos < sop_pos,
           f"§0@{s0_pos} SOP@{sop_pos}")
    for cid, name, needle in (
        ("P06", "禁止追问/等待确认", "禁止追问、禁止等待确认"),
        ("P07", "禁止启动团队协作", "禁止启动团队协作"),
        ("P08", "禁止输出闸门表", "禁止输出闸门表"),
        ("P09", "工具链缺失仍须产出", "工具链缺失不是不产出的理由"),
    ):
        record(cid, name, needle in lead)
    record("P10", "无阻塞性「先确认再进入下一阶段」", "本阶段结束向用户确认范围" not in lead)
    record("P11", "协作铁律标注仅完整工程模式适用", "本节仅完整工程模式适用" in lead)
    record("P12", "Phase 6 闸门标注完整工程模式限定", "完整工程模式限定" in lead)
    record("P13", "输出规范制品优先", "直答模式制品优先" in lead)

    # ---- P14–P16 技能加载（C53）----
    preloads = [f.name for f in agent_files if re.search(r"^skills:\s*\[", read(f), re.M)]
    record("P14", "6 个 Agent 无全局 skills 预加载", not preloads, "残留: " + (",".join(preloads) or "无"))
    ub = expert / "skills" / "ub-mode"
    ub_main, upstream = ub / "SKILL.md", ub / "references" / "UPSTREAM-SKILL.md"
    ub_text = read(ub_main) if ub_main.is_file() else ""
    gate_ok = "## 0. 三条覆盖上游原文的硬约束" in ub_text
    gate_early = gate_ok and ub_text.find("## 0. 三条覆盖上游原文的硬约束") < 1500
    record("P15", "ub-mode 主文件前置三条硬约束", gate_early)
    up_text = read(upstream) if upstream.is_file() else ""
    up_clean = (len(up_text.splitlines()) == 152
                and sum(1 for c in up_text if "\u4e00" <= c <= "\u9fff") == 0
                and "# First Make it Work" in up_text)
    record("P16", "上游逐字副本完整归档", up_clean, f"lines={len(up_text.splitlines())}")
    record("P17", "上游 MIT 许可证随包", (ub / "LICENSE").is_file())
    fl = expert / "skills" / "fw-lessons" / "SKILL.md"
    fl_text = read(fl) if fl.is_file() else ""
    sec3 = fl_text.split("## 3.", 1)[-1].split("## 4.", 1)[0] if "## 3." in fl_text else ""
    record("P18", "fw-lessons 闸门限定完整工程模式", "仅完整工程模式" in sec3 and "跳过本节" in sec3)
    for sk in pj.get("skills", []):
        sk_dir = expert / sk.lstrip("./")
        record(f"P19.{sk_dir.name}", f"技能 {sk_dir.name}/SKILL.md 存在", (sk_dir / "SKILL.md").is_file())

    # ---- P20–P24 平台硬约束回归 ----
    members = pj.get("members", [])
    record("P20", "members[] 用 name 且无 displayName",
           bool(members) and all("name" in m and "displayName" not in m
                                 and set(m["name"]) >= {"en", "zh"} for m in members),
           f"count={len(members)}")
    record("P21", "tags 3 个 / displayDescription.zh 40-50 字",
           len(pj.get("tags", [])) == 3 and 40 <= len(pj["displayDescription"]["zh"]) <= 50,
           f"zh_len={len(pj['displayDescription']['zh'])}")
    tools_hit = [f.name for f in agent_files if re.search(r"^tools:\s*", read(f), re.M)]
    record("P22", "Agent MD frontmatter 无 tools 字段", not tools_hit)
    turns = {}
    for f in agent_files:
        m = re.search(r"^maxTurns:\s*(\d+)", read(f), re.M)
        turns[f.stem] = int(m.group(1)) if m else 10**6
    lead_budget = turns.get(lead_name, 10**6) <= 100
    member_budget = all(v <= 60 for k, v in turns.items() if k != lead_name)
    record("P23", "maxTurns 预算（lead≤100 / 成员≤60）", lead_budget and member_budget, str(turns))
    av = expert / pj.get("avatar", "")
    av_ok = av.is_file() and av.stat().st_size <= 500 * 1024
    record("P24", "头像存在且 ≤500KB", av_ok, f"bytes={av.stat().st_size if av.is_file() else 'N/A'}")
    st = expert / "settings.json"
    st_ok = st.is_file() and json.loads(read(st)).get("agent") == lead_name
    record("P25", "settings.json.agent == agentName", st_ok)

    # ---- P26 内置可交付模板（C54：制品优先的确定性保障）----
    tpl = expert / "templates" / "minimal-freertos"
    need = ("main.c", "CMakeLists.txt", "FreeRTOSConfig.h", "README.md")
    missing = [n for n in need if not (tpl / n).is_file() or (tpl / n).stat().st_size < 200]
    honest = "E1" in read(tpl / "README.md") if (tpl / "README.md").is_file() else False
    record("P26", "内置最小工程模板齐全且标注 E1 未编译", not missing and honest,
           "缺失/过小: " + (",".join(missing) or "无"))
    record("P26b", "主理人 §0 引用该模板", "templates/minimal-freertos/" in lead)

    # ---- P27 Lxx / Cxx 编号互指 ----
    ref = expert / "skills" / "fw-lessons" / "references"
    crit = read(ref / "CRITERIA.md") if (ref / "CRITERIA.md").is_file() else ""
    less = read(ref / "LESSONS.md") if (ref / "LESSONS.md").is_file() else ""
    cs = set(re.findall(r"\*\*C(\d{2})\*\*", crit))
    cl = set(re.findall(r"\bC(\d{2})\b", less))
    ls = set(re.findall(r"\bL(\d{2})\b", less))
    cr = set(re.findall(r"\[L(\d{2})", crit))
    record("P27", "事故档案编号零悬空", bool(cs) and not (cl - cs) and not (cr - ls),
           f"C定义={len(cs)} L定义={len(ls)} 悬空C={sorted(cl - cs)} 悬空L={sorted(cr - ls)}")

    # ---- P28 zip 解压回读（可选）----
    if args.zip:
        zp: Path = args.zip.resolve()
        if not zp.is_file():
            record("P28", "zip 可回读", False, f"文件不存在 {zp}")
        else:
            with zipfile.ZipFile(zp) as z:
                names = z.namelist()
                pjn = next((n for n in names if n.endswith(".codebuddy-plugin/plugin.json")), None)
                if not pjn:
                    record("P28", "zip 可回读", False, "缺少 plugin.json")
                else:
                    zd = json.loads(z.read(pjn).decode("utf-8"))
                    prefix = pjn.split(".codebuddy-plugin/")[0]
                    zlead = z.read(prefix + f"agents/{lead_name}.md").decode("utf-8")
                    zagents = [n for n in names if n.startswith(prefix + "agents/") and n.endswith(".md")]
                    zpreload = any(re.search(r"^skills:\s*\[", z.read(n).decode("utf-8"), re.M)
                                   for n in zagents)
                    ok = (zd.get("version") == pj.get("version")
                          and "## §0 响应模式判定" in zlead
                          and not zpreload
                          and all("name" in m for m in zd.get("members", [])))
                    record("P28", "zip 回读与源一致（版本/直答/无预加载/members）", ok,
                           f"version={zd.get('version')} files={len(names)}")

    # ---- 输出 ----
    print("=" * 78)
    print("WorkBuddy 专家包沙箱预检（模拟无附件 / 单轮 / 低权限评测环境）")
    print(f"目标：{expert}")
    print("=" * 78)
    for cid, name, ok, detail in results:
        flag = "PASS" if ok else "FAIL"
        tail = f"  | {detail}" if detail else ""
        print(f"[{flag}] {cid:<10s} {name}{tail}")
    failed = [r for r in results if not r[2]]
    print("-" * 78)
    print(f"合计 {len(results)} 项，PASS {len(results) - len(failed)}，FAIL {len(failed)}")
    if failed:
        print("失败项：" + ", ".join(r[0] for r in failed))
        return 1
    print("结论：低权限沙箱下不存在已知的零产出路径，可提交评测。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
