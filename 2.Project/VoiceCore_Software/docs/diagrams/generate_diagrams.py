from __future__ import annotations

import os
import math
from PIL import Image, ImageDraw, ImageFont

OUT = r"D:\Project\VoiceCore\VoiceCore\docs\diagrams"
os.makedirs(OUT, exist_ok=True)

FONT_REG = r"C:\Windows\Fonts\msyh.ttc"
FONT_BOLD = r"C:\Windows\Fonts\msyhbd.ttc"

BG = (246, 248, 252)
NAVY = (11, 34, 57)
INK = (28, 39, 51)
MUTED = (91, 107, 124)
WHITE = (255, 255, 255)

HOST_FILL = (234, 242, 255)
HOST_BORDER = (47, 128, 237)
FW_FILL = (232, 247, 240)
FW_BORDER = (31, 157, 107)
HW_FILL = (255, 244, 229)
HW_BORDER = (242, 153, 74)
PURPLE_FILL = (243, 232, 255)
PURPLE_BORDER = (155, 81, 224)
GRAY_FILL = (244, 246, 249)
GRAY_BORDER = (176, 190, 197)
RED = (196, 63, 63)

ARROW = (69, 90, 100)


def f(size: int, bold: bool = False):
    return ImageFont.truetype(FONT_BOLD if bold else FONT_REG, size, index=0)


def wrap(text: str, font, max_width: int):
    lines = []
    for paragraph in text.split("\n"):
        if not paragraph:
            lines.append("")
            continue
        cur = ""
        for ch in paragraph:
            trial = cur + ch
            if font.getlength(trial) <= max_width or not cur:
                cur = trial
            else:
                lines.append(cur)
                cur = ch
        if cur:
            lines.append(cur)
    return lines


def text_block(draw, rect, text, font, fill=INK, align="center",
               valign="middle", pad=10, spacing=7):
    x, y, w, h = rect
    lines = wrap(text, font, w - pad * 2)
    line_h = font.size + spacing
    total = line_h * len(lines) - spacing
    if valign == "middle":
        ty = y + (h - total) / 2
    elif valign == "bottom":
        ty = y + h - total - pad
    else:
        ty = y + pad
    for line in lines:
        tw = font.getlength(line)
        if align == "center":
            tx = x + (w - tw) / 2
        elif align == "right":
            tx = x + w - pad - tw
        else:
            tx = x + pad
        draw.text((tx, ty), line, font=font, fill=fill)
        ty += line_h


def rounded(draw, rect, fill, outline, width=3, radius=18, shadow=True):
    x, y, w, h = rect
    if shadow:
        draw.rounded_rectangle((x + 5, y + 6, x + w + 5, y + h + 6),
                               radius=radius, fill=(15, 23, 42, 18))
    draw.rounded_rectangle((x, y, x + w, y + h), radius=radius,
                           fill=fill, outline=outline, width=width)


def card(draw, rect, title, body="", fill=WHITE, outline=GRAY_BORDER,
         title_size=25, body_size=20, title_color=INK, body_color=MUTED,
         accent=None):
    rounded(draw, rect, fill, outline, width=3, radius=18)
    x, y, w, h = rect
    if accent:
        draw.rounded_rectangle((x, y, x + w, y + 7), radius=4, fill=accent)
    if body:
        title_rect = (x, y + 10, w, 48)
        body_rect = (x, y + 56, w, h - 64)
        text_block(draw, title_rect, title, f(title_size, True),
                   title_color, align="center", valign="middle")
        text_block(draw, body_rect, body, f(body_size), body_color,
                   align="center", valign="middle", spacing=5)
    else:
        text_block(draw, (x, y + 5, w, h - 10), title, f(title_size, True),
                   title_color, align="center", valign="middle")


def panel(draw, rect, title, fill, border, label_color):
    rounded(draw, rect, fill, border, width=3, radius=28, shadow=False)
    x, y, w, h = rect
    draw.rounded_rectangle((x + 18, y + 18, x + 18 + 360, y + 18 + 46),
                           radius=12, fill=border)
    text_block(draw, (x + 18, y + 18, 360, 46), title, f(21, True),
               WHITE, align="center", valign="middle")


def arrow(draw, points, color=ARROW, width=4, head=15, dashed=False):
    pts = [(float(x), float(y)) for x, y in points]
    if dashed:
        dash, gap = 16, 11
        for i in range(len(pts) - 1):
            x1, y1 = pts[i]
            x2, y2 = pts[i + 1]
            length = math.hypot(x2 - x1, y2 - y1)
            if length == 0:
                continue
            ux, uy = (x2 - x1) / length, (y2 - y1) / length
            t = 0.0
            while t < length:
                e = min(t + dash, length)
                draw.line((x1 + ux * t, y1 + uy * t,
                           x1 + ux * e, y1 + uy * e), fill=color, width=width)
                t += dash + gap
    else:
        draw.line(pts, fill=color, width=width, joint="curve")
    x1, y1 = pts[-2]
    x2, y2 = pts[-1]
    ang = math.atan2(y2 - y1, x2 - x1)
    p1 = (x2 - head * math.cos(ang) + head * 0.55 * math.sin(ang),
          y2 - head * math.sin(ang) - head * 0.55 * math.cos(ang))
    p2 = (x2 - head * math.cos(ang) - head * 0.55 * math.sin(ang),
          y2 - head * math.sin(ang) + head * 0.55 * math.cos(ang))
    draw.polygon([(x2, y2), p1, p2], fill=color)


def label(draw, xy, txt, color=MUTED, size=18, anchor="mm", bg=BG):
    font = f(size, True)
    box = draw.textbbox(xy, txt, font=font, anchor=anchor)
    pad = 5
    draw.rounded_rectangle((box[0] - pad, box[1] - pad,
                            box[2] + pad, box[3] + pad),
                           radius=8, fill=bg)
    draw.text(xy, txt, font=font, fill=color, anchor=anchor)


# ============================================================
# 1. Architecture diagram
# ============================================================
W, H = 2400, 1600
img = Image.new("RGB", (W, H), BG)
d = ImageDraw.Draw(img, "RGBA")

# header
d.rectangle((0, 0, W, 180), fill=NAVY)
d.rectangle((0, 174, W, 180), fill=(47, 128, 237))
d.text((90, 48), "VoiceCore 工作原理图", font=f(58, True), fill=WHITE)
d.text((92, 124), "语音识别 · 模式过滤 · 动作执行 · HID 配置闭环",
       font=f(27), fill=(190, 210, 230))
d.text((1900, 66), "VoiceCore", font=f(30, True), fill=(120, 180, 255))
d.text((1900, 108), "Firmware + Host Tool", font=f(19), fill=(160, 190, 220))

# panels
panel(d, (60, 220, 620, 1290), "上位机 · Qt / C++", HOST_FILL, HOST_BORDER, HOST_BORDER)
panel(d, (720, 220, 960, 1290), "设备固件 · NDS32 + FreeRTOS", FW_FILL, FW_BORDER, FW_BORDER)
panel(d, (1720, 220, 620, 1290), "硬件与 PC 侧", HW_FILL, HW_BORDER, HW_BORDER)

# host cards
card(d, (100, 300, 540, 110), "主界面",
     "设备状态  /  语音指令  /  设置", accent=HOST_BORDER)
card(d, (100, 450, 260, 150), "语音指令配置",
     "组合键 · 宏序列\n（录制 / 手动编辑）", accent=HOST_BORDER)
card(d, (380, 450, 260, 150), "配置文件",
     "导入 / 导出\n.vcv / .json", accent=HOST_BORDER)
card(d, (100, 650, 540, 120), "HID Manager",
     "连接 · 帧收发 · 分片 · 超时重试", accent=HOST_BORDER)
card(d, (100, 820, 540, 110), "启动加载",
     "读取进度 · 完成状态", accent=HOST_BORDER)
card(d, (100, 980, 540, 110), "配置同步",
     "版本 / 按键 / 指令 / 模式", accent=HOST_BORDER)
card(d, (100, 1140, 540, 130), "配置缓存",
     "当前指令表 · 动作 · 模式 · 自动点击", accent=HOST_BORDER,
     title_size=23, body_size=19)

# host arrows
arrow(d, [(370, 410), (370, 430), (230, 430), (230, 450)])
arrow(d, [(370, 410), (370, 430), (510, 430), (510, 450)])
arrow(d, [(230, 600), (230, 625), (370, 625), (370, 650)])
arrow(d, [(510, 600), (510, 625), (370, 625), (370, 650)])
arrow(d, [(370, 770), (370, 795), (370, 820)], dashed=True)
arrow(d, [(370, 930), (370, 955), (370, 980)], dashed=True)
arrow(d, [(370, 1090), (370, 1115), (370, 1140)], dashed=True)
# host -> protocol (elbow to firmware)
arrow(d, [(640, 710), (680, 710), (680, 1070), (760, 1070)], host_color := HOST_BORDER,
      width=5)

# firmware top
card(d, (760, 300, 650, 110), "语音采集与 NLU 识别",
     "麦克风音频 → uni_nlu 指令识别", fill=WHITE, outline=FW_BORDER,
     accent=FW_BORDER)
# core container
rounded(d, (740, 440, 900, 330), (250, 255, 252), FW_BORDER, width=3, radius=22)
d.text((766, 456), "VoiceCore 核心", font=f(27, True), fill=FW_BORDER)
card(d, (760, 520, 195, 150), "模式管理",
     "触发指令\n成员白名单\n当前模式", fill=WHITE, outline=FW_BORDER,
     title_size=22, body_size=18, accent=FW_BORDER)
card(d, (970, 520, 195, 150), "固定指令",
     "唤醒 / 退出\n保持唤醒 / 自动点击\n解锁电脑", fill=WHITE, outline=FW_BORDER,
     title_size=22, body_size=18, accent=FW_BORDER)
card(d, (1180, 520, 195, 150), "上位机动作",
     "组合键\n宏序列\n多媒体键", fill=WHITE, outline=FW_BORDER,
     title_size=22, body_size=18, accent=FW_BORDER)
card(d, (1390, 520, 195, 150), "开发者默认",
     "默认动作表\n可扩展 / 可为空", fill=WHITE, outline=FW_BORDER,
     title_size=22, body_size=18, accent=FW_BORDER)

card(d, (760, 820, 390, 130), "动作执行器",
     "组合键 / 宏\n多媒体 / 自动点击", fill=WHITE, outline=FW_BORDER,
     accent=FW_BORDER)
card(d, (1180, 820, 420, 130), "CH9329 HID 桥",
     "键盘 · 鼠标 · 媒体键", fill=WHITE, outline=FW_BORDER,
     accent=FW_BORDER)
card(d, (760, 1010, 390, 120), "HID 协议处理",
     "帧解析 / 命令分发 / 分片", fill=WHITE, outline=FW_BORDER,
     accent=FW_BORDER)
card(d, (1180, 1010, 420, 120), "数据管理",
     "VA_XX · VM_XX · 配置档", fill=PURPLE_FILL, outline=PURPLE_BORDER,
     accent=PURPLE_BORDER)
card(d, (760, 1180, 390, 120), "OLED UI",
     "u8g2 · 状态 / 表情 / 时钟", fill=WHITE, outline=FW_BORDER,
     accent=FW_BORDER)
card(d, (1180, 1180, 420, 120), "Flash / EasyFlash",
     "配置持久化", fill=PURPLE_FILL, outline=PURPLE_BORDER,
     accent=PURPLE_BORDER)

# firmware arrows
arrow(d, [(1410, 355), (1760, 355)], color=HW_BORDER, width=5)
label(d, (1585, 380), "语音输入", HW_BORDER, 17)
arrow(d, [(1085, 410), (1085, 440)], color=FW_BORDER, width=5)
arrow(d, [(1190, 770), (1190, 820)], color=FW_BORDER, width=5)
arrow(d, [(1150, 885), (1180, 885)], color=FW_BORDER, width=5)
arrow(d, [(1600, 885), (1680, 885), (1680, 965), (1760, 965)], color=FW_BORDER, width=5)
arrow(d, [(1390, 1010), (1390, 770)], color=PURPLE_BORDER, width=4, dashed=True)
label(d, (1435, 978), "读取配置", PURPLE_BORDER, 16, bg=FW_FILL)
arrow(d, [(1150, 1070), (1180, 1070)], color=PURPLE_BORDER, width=4, dashed=True)
arrow(d, [(1390, 1130), (1390, 1180)], color=PURPLE_BORDER, width=4)
arrow(d, [(1180, 1240), (1150, 1240)], color=PURPLE_BORDER, width=4)
label(d, (1420, 1150), "读写", PURPLE_BORDER, 16)
# core -> UI (route left of panel)
arrow(d, [(740, 760), (720, 760), (720, 1240), (760, 1240)], color=FW_BORDER,
      width=4, dashed=True)
label(d, (700, 1030), "状态", FW_BORDER, 16)
# UI -> OLED
arrow(d, [(1150, 1240), (1700, 1240), (1700, 1220), (1760, 1220)],
      color=HW_BORDER, width=4, dashed=True)
label(d, (1480, 1265), "显示", HW_BORDER, 16)
# data -> flash
arrow(d, [(1600, 1070), (1690, 1070), (1690, 1220), (2040, 1220)],
      color=PURPLE_BORDER, width=4, dashed=True)
label(d, (1830, 1245), "配置存储", PURPLE_BORDER, 16)

# right/hardware cards
card(d, (1760, 300, 520, 110), "麦克风 / 音频输入",
     "用户语音", fill=WHITE, outline=HW_BORDER, accent=HW_BORDER)
card(d, (1760, 740, 520, 130), "PC 应用程序",
     "游戏 / 办公 / 系统", fill=WHITE, outline=HW_BORDER, accent=HW_BORDER)
card(d, (1760, 920, 520, 90), "USB HID 输出",
     "键盘 / 鼠标 / 媒体键", fill=WHITE, outline=HW_BORDER, accent=HW_BORDER)
card(d, (1760, 1160, 240, 120), "OLED 显示屏",
     "状态 / 反馈", fill=WHITE, outline=HW_BORDER,
     title_size=22, body_size=18, accent=HW_BORDER)
card(d, (2040, 1160, 240, 120), "Flash 存储",
     "配置持久化", fill=PURPLE_FILL, outline=PURPLE_BORDER,
     title_size=22, body_size=18, accent=PURPLE_BORDER)
arrow(d, [(2020, 920), (2020, 870)], color=HW_BORDER, width=5)
label(d, (2050, 895), "HID 输入", HW_BORDER, 16)

# flow numbers
for num, xy, txt in [
    ("1", (1160, 225), "语音识别"),
    ("2", (1620, 785), "动作执行"),
    ("3", (680, 560), "配置下发"),
]:
    cx, cy = xy
    d.ellipse((cx - 20, cy - 20, cx + 20, cy + 20), fill=NAVY)
    d.text((cx, cy), num, font=f(20, True), fill=WHITE, anchor="mm")
    d.text((cx + 30, cy - 12), txt, font=f(18, True), fill=NAVY)

# footer legend
d.rounded_rectangle((60, 1530, 2340, 1578), radius=10, fill=(237, 242, 247))
legend = [
    (HOST_BORDER, "上位机配置链路"),
    (FW_BORDER, "固件识别与执行链路"),
    (HW_BORDER, "硬件 / PC 输出"),
    (PURPLE_BORDER, "Flash 持久化"),
]
x = 100
for color, txt in legend:
    d.ellipse((x, 1544, x + 16, 1560), fill=color)
    d.text((x + 24, 1541), txt, font=f(19), fill=MUTED)
    x += 420

img.save(os.path.join(OUT, "VoiceCore_工作原理图.png"))
print("architecture saved")

# ============================================================
# 2. Startup / configuration flow
# ============================================================
W, H = 1900, 2520
img = Image.new("RGB", (W, H), BG)
d = ImageDraw.Draw(img, "RGBA")
d.rectangle((0, 0, W, 170), fill=NAVY)
d.rectangle((0, 164, W, 170), fill=HOST_BORDER)
d.text((90, 42), "VoiceCore 启动与配置流程图", font=f(54, True), fill=WHITE)
d.text((92, 116), "从加载设备信息到在线配置 / 配置文件恢复", font=f(25), fill=(190, 210, 230))

def proc(rect, txt, fill=WHITE, outline=HOST_BORDER, title_size=24, body_size=20):
    rounded(d, rect, fill, outline, width=3, radius=16)
    text_block(d, rect, txt, f(title_size, True), INK, align="center", valign="middle")

def diamond(rect, txt, fill=(255, 250, 235), outline=(230, 150, 40)):
    x, y, w, h = rect
    cx, cy = x + w / 2, y + h / 2
    d.polygon([(cx, y), (x + w, cy), (cx, y + h), (x, cy)],
              fill=fill, outline=outline, width=3)
    text_block(d, (x + 55, y + 24, w - 110, h - 48), txt, f(22, True),
               INK, align="center", valign="middle")

def small(rect, txt, fill=GRAY_FILL, outline=GRAY_BORDER):
    rounded(d, rect, fill, outline, width=3, radius=14)
    text_block(d, rect, txt, f(19, True), INK, align="center", valign="middle")

# main lane
proc((650, 220, 600, 86), "启动 VoiceCore")
proc((650, 340, 600, 86), "显示加载界面")
proc((650, 460, 600, 86), "自动连接上次使用的设备")
diamond((600, 590, 700, 160), "连接成功？")
small((1440, 610, 360, 110), "显示未连接提示\n进入主界面", (255, 235, 235), (205, 92, 92))
arrow(d, [(650, 263), (650, 340)])
arrow(d, [(650, 426), (650, 460)])
arrow(d, [(650, 546), (650, 590)])
arrow(d, [(1300, 670), (1440, 670)], color=RED, width=4)
label(d, (1370, 645), "否", RED, 18)

proc((500, 790, 900, 120), "读取设备信息\n版本 · 按键配置 · 状态 · 显示 · 休眠\n语音指令 · 动作 · 模式 · 当前模式",
     title_size=24, body_size=19)
arrow(d, [(950, 750), (950, 790)], color=FW_BORDER, width=5)
label(d, (1010, 770), "是", FW_BORDER, 18)

diamond((600, 950, 700, 170), "全部读取完成？")
small((1440, 990, 360, 110), "显示超时 / 断开提示\n进入主界面", (255, 235, 235), (205, 92, 92))
arrow(d, [(950, 910), (950, 950)])
arrow(d, [(1300, 1035), (1440, 1035)], color=RED, width=4)
label(d, (1370, 1010), "否", RED, 18)

proc((650, 1170, 600, 86), "显示“加载完成”\n保持 600ms", fill=(235, 250, 240), outline=FW_BORDER)
arrow(d, [(950, 1120), (950, 1170)], color=FW_BORDER, width=5)
label(d, (1010, 1145), "是", FW_BORDER, 18)
proc((650, 1300, 600, 86), "进入主界面", fill=(235, 245, 255), outline=HOST_BORDER)
arrow(d, [(950, 1256), (950, 1300)])

proc((650, 1430, 600, 86), "用户操作", fill=(255, 250, 235), outline=(230, 150, 40))
arrow(d, [(950, 1386), (950, 1430)])

# config branches
branch_y = 1580
card(d, (120, 1570, 460, 130), "语音指令动作", "录制 / 手动编辑\n组合键 · 宏 · 多媒体", fill=WHITE,
     outline=HOST_BORDER, accent=HOST_BORDER, title_size=22, body_size=18)
card(d, (720, 1570, 460, 130), "语音模式", "触发指令\n成员白名单", fill=WHITE,
     outline=HOST_BORDER, accent=HOST_BORDER, title_size=22, body_size=18)
card(d, (1320, 1570, 460, 130), "自动点击模式", "鼠标 / 按键\n次数 · 间隔", fill=WHITE,
     outline=HOST_BORDER, accent=HOST_BORDER, title_size=22, body_size=18)
# rail
d.line((950, 1516, 950, 1545), fill=HOST_BORDER, width=4)
d.line((350, 1545, 1550, 1545), fill=HOST_BORDER, width=4)
for x in (350, 950, 1550):
    arrow(d, [(x, 1545), (x, 1570)])
label(d, (950, 1545), "在线配置", HOST_BORDER, 17)

proc((650, 1770, 600, 86), "HID 协议下发 SET_*", fill=WHITE, outline=HOST_BORDER)
for x in (350, 950, 1550):
    arrow(d, [(x, 1700), (x, 1730), (950, 1730), (950, 1770)], color=HOST_BORDER, width=4)
proc((650, 1890, 600, 86), "设备校验并写入 Flash", fill=PURPLE_FILL, outline=PURPLE_BORDER)
arrow(d, [(950, 1856), (950, 1890)], color=PURPLE_BORDER, width=4)
proc((650, 2010, 600, 86), "返回配置成功 / 刷新界面", fill=WHITE, outline=HOST_BORDER)
arrow(d, [(950, 1976), (950, 2010)])
proc((700, 2130, 500, 80), "结束")
arrow(d, [(950, 2096), (950, 2130)])

# file config side
card(d, (120, 1850, 400, 120), "导出配置", "读取设备配置\n保存 .vcv / .json", fill=(240, 248, 255),
     outline=HOST_BORDER, accent=HOST_BORDER, title_size=22, body_size=18)
card(d, (120, 2020, 400, 120), "导入配置", "匹配 cmd / asr\n逐条下发", fill=(240, 248, 255),
     outline=HOST_BORDER, accent=HOST_BORDER, title_size=22, body_size=18)
arrow(d, [(520, 1910), (600, 1910), (600, 1813), (650, 1813)], color=HOST_BORDER,
      width=4, dashed=True)
label(d, (545, 1840), "保存", HOST_BORDER, 16)
arrow(d, [(520, 2080), (590, 2080), (590, 2053), (650, 2053)], color=HOST_BORDER,
      width=4, dashed=True)
label(d, (545, 2055), "恢复", HOST_BORDER, 16)

# footer note
d.rounded_rectangle((120, 2290, 1780, 2380), radius=12, fill=(237, 242, 247))
d.text((145, 2310), "说明：加载界面只会在版本、按键配置、语音指令/动作、模式等全部读取完成后显示“加载完成”；",
       font=f(19), fill=MUTED)
d.text((145, 2342), "超时或断开时显示对应提示，不会误报完成。", font=f(19), fill=MUTED)

img.save(os.path.join(OUT, "VoiceCore_启动与配置流程图.png"))
print("startup flow saved")

# ============================================================
# 3. Voice execution flow
# ============================================================
W, H = 1800, 2380
img = Image.new("RGB", (W, H), BG)
d = ImageDraw.Draw(img, "RGBA")
d.rectangle((0, 0, W, 170), fill=NAVY)
d.rectangle((0, 164, W, 170), fill=FW_BORDER)
d.text((90, 42), "VoiceCore 语音执行流程图", font=f(54, True), fill=WHITE)
d.text((92, 116), "识别 → 固定指令 / 模式过滤 → 自定义动作 / 开发者默认 → HID 输出", font=f(25),
       fill=(190, 230, 215))

def proc2(rect, txt, fill=WHITE, outline=FW_BORDER, size=24):
    rounded(d, rect, fill, outline, width=3, radius=16)
    text_block(d, rect, txt, f(size, True), INK, align="center", valign="middle")

def diamond2(rect, txt):
    x, y, w, h = rect
    cx, cy = x + w / 2, y + h / 2
    d.polygon([(cx, y), (x + w, cy), (cx, y + h), (x, cy)],
              fill=(255, 250, 235), outline=(230, 150, 40), width=3)
    text_block(d, (x + 60, y + 22, w - 120, h - 44), txt, f(22, True),
               INK, align="center", valign="middle")

def side2(rect, txt, fill=(255, 245, 245), outline=(205, 92, 92), size=20):
    rounded(d, rect, fill, outline, width=3, radius=14)
    text_block(d, rect, txt, f(size, True), INK, align="center", valign="middle")

proc2((650, 220, 500, 80), "用户说出语音指令", fill=(235, 250, 240), outline=FW_BORDER)
proc2((600, 340, 600, 90), "麦克风采集 + NLU 识别")
arrow(d, [(900, 300), (900, 340)], color=FW_BORDER, width=5)
diamond2((600, 480, 600, 160), "固定系统指令？")
arrow(d, [(900, 430), (900, 480)], color=FW_BORDER, width=5)
side2((1320, 480, 380, 130), "执行固定动作\n唤醒 / 保持唤醒\n自动点击 / 解锁")
arrow(d, [(1200, 560), (1320, 560)], color=(205, 92, 92), width=4)
label(d, (1260, 535), "是", (205, 92, 92), 18)

diamond2((600, 700, 600, 160), "模式触发指令？")
arrow(d, [(900, 640), (900, 700)], color=FW_BORDER, width=5)
label(d, (930, 670), "否", FW_BORDER, 18)
side2((1320, 700, 380, 150), "切换当前激活模式\n上报 ACTIVE_VOICE_MODE\nOLED / 主机同步\n完成（不发送 HID）", (240, 248, 255), HOST_BORDER, 18)
arrow(d, [(1200, 780), (1320, 780)], color=HOST_BORDER, width=4)
label(d, (1260, 755), "是", HOST_BORDER, 18)

diamond2((600, 920, 600, 160), "当前模式允许？")
arrow(d, [(900, 860), (900, 920)], color=FW_BORDER, width=5)
label(d, (930, 890), "否", FW_BORDER, 18)
side2((1320, 930, 380, 110), "静默忽略\n不执行、不报错", (245, 245, 245), GRAY_BORDER)
arrow(d, [(1200, 1000), (1320, 1000)], color=RED, width=4)
label(d, (1260, 975), "否", RED, 18)

diamond2((600, 1140, 600, 160), "有上位机自定义动作？")
arrow(d, [(900, 1080), (900, 1140)], color=FW_BORDER, width=5)
label(d, (930, 1110), "是", FW_BORDER, 18)
side2((1320, 1140, 380, 150), "执行组合键 / 宏序列\n多媒体键\n（Flash VA_XX）", (240, 248, 255), HOST_BORDER, 18)
arrow(d, [(1200, 1220), (1320, 1220)], color=HOST_BORDER, width=4)
label(d, (1260, 1195), "是", HOST_BORDER, 18)

diamond2((600, 1360, 600, 160), "有开发者默认动作？")
arrow(d, [(900, 1300), (900, 1360)], color=FW_BORDER, width=5)
label(d, (930, 1330), "否", FW_BORDER, 18)
side2((1320, 1360, 380, 110), "执行开发者默认动作\nvoice_default_actions.c", (240, 255, 245), FW_BORDER)
arrow(d, [(1200, 1440), (1320, 1440)], color=FW_BORDER, width=4)
label(d, (1260, 1415), "是", FW_BORDER, 18)

side2((650, 1580, 500, 100), "无操作\n静默忽略", (245, 245, 245), GRAY_BORDER)
arrow(d, [(900, 1520), (900, 1580)], color=GRAY_BORDER, width=4)
label(d, (930, 1550), "否", GRAY_BORDER, 18)

# execution join rail (right)
d.line((1700, 545, 1760, 545), fill=FW_BORDER, width=4)
d.line((1700, 1220, 1760, 1220), fill=HOST_BORDER, width=4)
d.line((1700, 1440, 1760, 1440), fill=FW_BORDER, width=4)
# vertical rail down to CH9329 box
d.line((1760, 545, 1760, 1705), fill=ARROW, width=4)
for y in (545, 1220, 1440):
    d.ellipse((1752, y - 7, 1768, y + 7), fill=ARROW)

proc2((650, 1730, 500, 86), "CH9329 发送 HID 数据", fill=(255, 248, 235), outline=HW_BORDER)
arrow(d, [(1760, 1705), (1760, 1773), (1150, 1773)], color=HW_BORDER, width=4)
label(d, (1450, 1748), "动作执行", HW_BORDER, 17)
proc2((650, 1850, 500, 86), "PC 应用程序响应", fill=(255, 248, 235), outline=HW_BORDER)
arrow(d, [(900, 1816), (900, 1850)], color=HW_BORDER, width=4)
proc2((650, 1970, 500, 86), "OLED / 上位机状态反馈", fill=(235, 250, 240), outline=FW_BORDER)
arrow(d, [(900, 1936), (900, 1970)], color=FW_BORDER, width=4)
proc2((700, 2090, 400, 80), "结束", fill=(245, 245, 245), outline=GRAY_BORDER)
arrow(d, [(900, 2056), (900, 2090)], color=GRAY_BORDER, width=4)

# note
d.rounded_rectangle((120, 2200, 1680, 2290), radius=12, fill=(237, 242, 247))
d.text((145, 2220), "优先级：固定系统指令 > 模式触发/模式白名单 > 上位机自定义动作 > 开发者默认动作 > 无操作。",
       font=f(19), fill=MUTED)
d.text((145, 2252), "普通指令默认无动作；用户可通过上位机配置组合键/宏，开发者也可在默认动作表中注册。",
       font=f(19), fill=MUTED)

img.save(os.path.join(OUT, "VoiceCore_语音执行流程图.png"))
print("voice flow saved")
