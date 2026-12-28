#!/usr/bin/env python3
"""
从 VoiceCore语音指令表.xlsx 解析语音指令数据，生成 voice_commands.json。

新文件格式（2026-07-10）：
  Sheet "模式"       — 所有工作模式及其进入语音指令
  其他 Sheet（按模式名命名）— 该模式下的子环境及每个子环境的语音指令

输出 JSON 结构供 VoiceCommandWidget 在界面中树形列显示。
"""

import json
import openpyxl
import os
import sys

# ── 文本规范化 ──
def norm(s):
    if not s:
        return ""
    for punc in "，。、；：？！""''「」（）【】《》—…·":
        s = s.replace(punc, "")
    return s.strip()


def safe_str(v):
    if v is None:
        return ""
    return str(v).strip()


# ── 协议列表解析（可选） ──
def build_tag_lookup(proto_path):
    if not os.path.isfile(proto_path):
        print(f"[提示] 协议列表文件不存在: {proto_path}")
        print("[提示] 跳过语义标签匹配，仅生成指令列表。")
        return {}

    wb = openpyxl.load_workbook(proto_path)
    if '命令词预处理' not in wb.sheetnames:
        print(f"[警告] 找不到 '命令词预处理' 工作表，跳过标签匹配")
        return {}

    ws = wb['命令词预处理']
    tag_map = {}
    for row in ws.iter_rows(min_row=2, max_row=ws.max_row, values_only=True):
        tag, cmd_word, func_type, broadcast, mode, _, _ = (
            (row + (None,) * 7)[:7]
        )
        if tag is None or cmd_word is None:
            continue
        tag = int(tag)
        cmd_word = str(cmd_word).strip()
        func_type = safe_str(func_type)
        broadcast = safe_str(broadcast)
        key = norm(cmd_word)
        tag_map.setdefault(key, []).append((tag, cmd_word, func_type, broadcast))

    print(f"协议列表: {len(tag_map)} 个独特命令词")
    return tag_map


def lookup_tag(text, tag_map):
    if not text or not tag_map:
        return None, None
    n = norm(text)
    if n in tag_map:
        entry = tag_map[n][0]
        return entry[0], entry[1]
    return None, None


# ── Sheet 类型检测 ──
def detect_mode_sheet(header):
    """检测是否为模式总表（第一个工作表），表头含"模式"列"""
    return any("模式" in str(h) for h in header if h)


def detect_simple_env_sheet(header):
    """检测简化格式（宏模式、自动点击模式），只有环境/进入指令/action"""
    clean = [safe_str(h).lower() for h in header]
    # 至少包含"环境"和"进入指令"列
    has_env = any("环境" in h for h in clean)
    has_enter = any("进入" in h or "enter" in h for h in clean)
    has_cmd = any("语音" in h or "命令" in h or "cmd" in h for h in clean)
    # 如果有语音指令列，就是完整格式
    return has_env and has_enter and not has_cmd


def detect_full_env_sheet(header):
    """检测完整格式（办公模式、游戏模式），包含 环境/进入/退出/语音指令/执行操作"""
    clean = [safe_str(h).lower() for h in header]
    has_env = any("环境" in h for h in clean)
    has_enter = any("进入" in h or "enter" in h for h in clean)
    has_exit = any("退出" in h or "exit" in h for h in clean)
    has_cmd = any("语音" in h or "命令" in h or "cmd" in h for h in clean)
    has_op = any("操作" in h or "operate" in h for h in clean)
    return has_env and has_enter and has_cmd and (has_op or has_exit)


# ── 模式总表解析 ──
def parse_mode_sheet(ws, tag_map):
    """解析 '模式' 工作表 → 模式列表（每个模式作为一个 group）"""
    groups = []

    for row in ws.iter_rows(min_row=2, values_only=True):
        vals = [v for v in row]
        mode_name = vals[0] if len(vals) > 0 else None
        enter_voice = vals[1] if len(vals) > 1 else None

        if mode_name is not None and safe_str(mode_name):
            g = {
                "name": safe_str(mode_name),
                "enterVoice": safe_str(enter_voice) if enter_voice else "",
                "exitVoice": "",
                "items": [],
                "subGroups": []
            }
            if enter_voice:
                tag, _ = lookup_tag(enter_voice, tag_map)
                if tag is not None:
                    g["enterTag"] = tag
            groups.append(g)

    return groups


# ── 简单环境表解析（宏模式、自动点击模式） ──
def parse_simple_env_sheet(ws, tag_map):
    """
    格式：环境 | 进入指令 [| action]
    每条进入指令作为一个 subVoice 项。
    """
    groups = []
    current_group = None
    rows = list(ws.iter_rows(min_row=2, values_only=True))

    for row in rows:
        vals = [v for v in row]
        env_name = vals[0] if len(vals) > 0 else None
        enter_voice = vals[1] if len(vals) > 1 else None
        action = vals[2] if len(vals) > 2 else None

        if env_name is not None and safe_str(env_name):
            # 新环境
            if current_group and current_group["items"]:
                groups.append(current_group)
            current_group = {
                "name": safe_str(env_name),
                "enterVoice": "",
                "exitVoice": "",
                "items": [],
                "subGroups": []
            }

        if current_group and enter_voice is not None and safe_str(enter_voice):
            item = {"subVoice": safe_str(enter_voice)}
            if action is not None and safe_str(action):
                item["action"] = safe_str(action)
            tag, _ = lookup_tag(enter_voice, tag_map)
            if tag is not None:
                item["semanticTag"] = tag
            current_group["items"].append(item)

    if current_group and current_group["items"]:
        groups.append(current_group)

    return groups


# ── 完整环境表解析（办公模式、游戏模式） ──
def parse_full_env_sheet(ws, tag_map):
    """
    格式：环境 | 进入指令 | 退出指令 | 语音指令 | 执行操作 [| action ...]
    
    处理规则：
    - 环境名变化 → 新 group
    - 环境名为 None，但进入/退出指令变化 → 新 subGroup（子环境）
    - 其余行 → 语音指令条目
    """
    groups = []
    current_group = None
    current_subgroup = None
    rows = list(ws.iter_rows(min_row=2, values_only=True))

    # 检测列数，确定各个列的索引
    header_row = list(next(ws.iter_rows(min_row=1, max_row=1, values_only=True), []))
    header_lower = [safe_str(h).lower() for h in header_row]

    # 映射列名到索引
    col_map = {}
    for i, hl in enumerate(header_lower):
        if "环境" in hl:
            col_map["env"] = i
        elif "进入" in hl or "enter" in hl:
            col_map["enter"] = i
        elif "退出" in hl or "exit" in hl:
            col_map["exit"] = i
        elif "语音" in hl or "命令" in hl:
            col_map["cmd"] = i
        elif "操作" in hl or "operate" in hl:
            col_map["operate"] = i
        elif "动作" in hl or "action" in hl:
            col_map["action"] = i

    env_idx = col_map.get("env", 0)
    enter_idx = col_map.get("enter", 1)
    exit_idx = col_map.get("exit", 2)
    cmd_idx = col_map.get("cmd", 3)
    op_idx = col_map.get("operate", 4)
    act_idx = col_map.get("action", None)

    for row in rows:
        vals = [v for v in row]

        env_name = vals[env_idx] if env_idx < len(vals) else None
        enter_v = vals[enter_idx] if enter_idx < len(vals) else None
        exit_v = vals[exit_idx] if exit_idx < len(vals) else None
        voice = vals[cmd_idx] if cmd_idx < len(vals) else None
        operate = vals[op_idx] if op_idx < len(vals) else None
        action = vals[act_idx] if act_idx is not None and act_idx < len(vals) else None

        env_name_s = safe_str(env_name) if env_name is not None else ""
        enter_v_s = safe_str(enter_v) if enter_v is not None else ""
        exit_v_s = safe_str(exit_v) if exit_v is not None else ""

        if env_name_s:
            # 新环境 → 新 group
            current_subgroup = None
            if current_group and current_group["items"]:
                groups.append(current_group)
            current_group = {
                "name": env_name_s,
                "enterVoice": enter_v_s,
                "exitVoice": exit_v_s,
                "items": [],
                "subGroups": []
            }
            if enter_v_s:
                tag, _ = lookup_tag(enter_v_s, tag_map)
                if tag is not None:
                    current_group["enterTag"] = tag
            if exit_v_s:
                tag, _ = lookup_tag(exit_v_s, tag_map)
                if tag is not None:
                    current_group["exitTag"] = tag
            # 同一行可能同时有语音指令（如「通用环境」和「全选」在同一行）
            if voice is None or not safe_str(voice):
                continue

        if not env_name_s and enter_v_s and current_group is not None:
            # 进入/退出指令变化 → 当前 group 内的子环境
            # 检查是否是新的子环境（不同于当前子环境或不同的进入指令）
            if current_subgroup is None or current_subgroup["enterVoice"] != enter_v_s:
                current_subgroup = {
                    "name": enter_v_s,  # 子环境名暂用进入指令，后面美化
                    "enterVoice": enter_v_s,
                    "exitVoice": exit_v_s,
                    "items": [],
                    "subGroups": []
                }
                if enter_v_s:
                    tag, _ = lookup_tag(enter_v_s, tag_map)
                    if tag is not None:
                        current_subgroup["enterTag"] = tag
                if exit_v_s:
                    tag, _ = lookup_tag(exit_v_s, tag_map)
                    if tag is not None:
                        current_subgroup["exitTag"] = tag
                current_group["subGroups"].append(current_subgroup)

            if voice is not None and safe_str(voice):
                item = {"voice": safe_str(voice)}
                if operate is not None and safe_str(operate):
                    item["operate"] = safe_str(operate)
                if action is not None and safe_str(action):
                    item["action"] = safe_str(action)
                tag, _ = lookup_tag(voice, tag_map)
                if tag is None and "/" in safe_str(voice):
                    for variant in safe_str(voice).split("/"):
                        variant = variant.strip()
                        if variant:
                            tag, _ = lookup_tag(variant, tag_map)
                            if tag is not None:
                                break
                if tag is not None:
                    item["semanticTag"] = tag
                current_subgroup["items"].append(item)
            continue

        # 普通语音指令行（无环境名、无进入指令变化）
        if voice is not None and safe_str(voice):
            item = {"voice": safe_str(voice)}
            if operate is not None and safe_str(operate):
                item["operate"] = safe_str(operate)
            if action is not None and safe_str(action):
                item["action"] = safe_str(action)
            tag, _ = lookup_tag(voice, tag_map)
            if tag is None and "/" in safe_str(voice):
                for variant in safe_str(voice).split("/"):
                    variant = variant.strip()
                    if variant:
                        tag, _ = lookup_tag(variant, tag_map)
                        if tag is not None:
                            break
            if tag is not None:
                item["semanticTag"] = tag

            if current_subgroup is not None:
                current_subgroup["items"].append(item)
            elif current_group is not None:
                current_group["items"].append(item)

    if current_group and current_group["items"]:
        groups.append(current_group)

    # 美化子环境名：去掉"进入"前缀
    for g in groups:
        for sg in g.get("subGroups", []):
            name = sg["name"]
            for prefix in ["进入", "打开", "启动", "切换至"]:
                if name.startswith(prefix):
                    name = name[len(prefix):]
                    break
            sg["name"] = name

    return groups


# ── 主流程 ──
def main():
    res_dir = os.path.dirname(__file__)
    src_path = os.path.join(res_dir, "VoiceCore语音指令表.xlsx")
    proto_path = os.path.join(res_dir, "命令词播报词协议列表.xlsx")
    out_path = os.path.join(res_dir, "voice_commands.json")

    if not os.path.isfile(src_path):
        print(f"[错误] 找不到源文件: {src_path}", file=sys.stderr)
        sys.exit(1)

    tag_map = build_tag_lookup(proto_path)

    wb = openpyxl.load_workbook(src_path)
    print(f"工作表: {wb.sheetnames}")

    result = []
    mode_entry_done = False

    for sheet_name in wb.sheetnames:
        ws = wb[sheet_name]
        header = list(next(ws.iter_rows(min_row=1, max_row=1, values_only=True), []))

        if not mode_entry_done and detect_mode_sheet(header):
            groups = parse_mode_sheet(ws, tag_map)
            if groups:
                result.append({
                    "name": safe_str(sheet_name),
                    "groups": groups
                })
                mode_entry_done = True
                print(f"  [模式总表] {sheet_name} → {len(groups)} 个模式")
            continue

        if detect_full_env_sheet(header):
            groups = parse_full_env_sheet(ws, tag_map)
            if groups:
                result.append({
                    "name": safe_str(sheet_name),
                    "groups": groups
                })
            # 统计子环境
            total_envs = len(groups)
            total_sub = 0
            total_items = 0
            for grp in groups:
                total_items += len(grp["items"])
                sgs = grp.get("subGroups", [])
                total_sub += len(sgs)
                for sg in sgs:
                    total_items += len(sg["items"])
            print(f"  [完整环境] {sheet_name} → {total_envs} 个环境, {total_sub} 个子环境, {total_items} 条指令")
            continue

        if detect_simple_env_sheet(header):
            groups = parse_simple_env_sheet(ws, tag_map)
            if groups:
                result.append({
                    "name": safe_str(sheet_name),
                    "groups": groups
                })
            print(f"  [简单环境] {sheet_name} → {len(groups)} 个环境")
            continue

        print(f"  ⚠ 跳过未知格式工作表: {sheet_name}")

    # 写 JSON
    with open(out_path, "w", encoding="utf-8") as f:
        json.dump(result, f, ensure_ascii=False, indent=2)

    # 统计
    total_items = 0
    total_subgroups = 0
    total_groups = 0
    matched = 0
    for sheet in result:
        for g in sheet["groups"]:
            total_groups += 1
            total_items += len(g["items"])
            for item in g["items"]:
                if "semanticTag" in item:
                    matched += 1
            total_subgroups += len(g.get("subGroups", []))
            for sg in g.get("subGroups", []):
                for item in sg["items"]:
                    total_items += 1
                    if "semanticTag" in item:
                        matched += 1

    print(f"\n已生成: {out_path} ({os.path.getsize(out_path)} 字节)")
    print(f"总计: {len(result)} 个分类, {total_groups} 个组, "
          f"{total_subgroups} 个子组, {total_items} 条指令")
    if tag_map:
        print(f"语义标签匹配: {matched}/{total_items}")
    else:
        print("语义标签: 未匹配（无协议列表文件）")


if __name__ == "__main__":
    main()
