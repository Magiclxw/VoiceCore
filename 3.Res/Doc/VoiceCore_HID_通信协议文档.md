# VoiceCore HID 通信协议规范 V3

> 项目：VoiceCore
> 协议栈：基于 USB HID 的定制帧格式  
> 最后更新：2026-06-16  

---

## 1. 物理层

通过 USB HID 接口通信，HID 报告长度为 64 字节。

---

## 2. 帧格式

所有消息封装在统一帧结构中进行传输。

| 偏移 | 长度 | 字段 | 说明 |
|------|------|------|------|
| 0 | 1 | **TYPE** | 命令类型（见 §3） |
| 1 | 1 | **LEN** | 数据载荷长度（字节数） |
| 2 | LEN | **DATA** | 数据载荷 |

### 2.1 HID 传输层

HID 报告固定为 64 字节。

**发送端：** 将协议帧前附加 1 字节报告 ID（`0x00`）和 1 字节帧长度后写入 HID。
```
发送缓冲区 = [0x00] [frame.length()] [TYPE] [LEN] [DATA...]
```

**接收端：**
- 首字节（`buf[0]`）= 本包有效数据字节数
- `buf[1..dataLen]` = 协议帧数据（即 `[TYPE][LEN][DATA]`）
- 剩余字节 = 填充（忽略）

### 2.2 约束

| 参数 | 最大值 | 说明 |
|------|--------|------|
| LEN | 62 | HID 报告 64 字节 - 报告 ID(1) - 数据长度字节(1) |
| DATA | 62 | 同上 |

---

## 3. 命令类型

### 3.1 系统命令

| 代码 | 名称 | 方向 | 说明 | 数据 |
|------|------|------|------|------|
| `0x01` | **SAVE** | 主机 → 设备 | 保存当前配置到 Flash | 无 |
| `0x02` | **RESET** | 主机 → 设备 | 恢复出厂设置 | 无 |
| `0x03` | **GET_STATUS** | 主机 → 设备 | 请求设备发送当前状态 | 无 |
| `0x04` | **STATUS_DATA** | 设备 → 主机 | 设备发送状态数据 | `[mode:1][sub_data...]` |
| `0x05` | **SET_MODE** | 主机 → 设备 | 设置设备模式和子状态 | `[mode:1][data0:1]...` |

### 3.2 SET 配置（主机 → 设备）

| 代码 | 名称 | 说明 |
|------|------|------|
| `0x06` | **SET_COMBO** | 为按键分配修饰键 + 1~6 个键码 |
| `0x07` | **SET_MACRO** | 为按键分配宏序列 |
| `0x08` | **SET_AUTOCLICK** | 为按键分配自动连击（鼠标或按键） |
| `0x17` | **SET_WAKEUP_TIME** | 主机 → 设备 | 设置设备唤醒持续时间 | `[time:4]` |

### 3.3 GET 配置对（主机 → 设备，设备 → 主机）

| 代码 | 名称 | 方向 | 数据请求/响应 |
|------|------|------|-------------|
| `0x09` | **GET_COMBO_CONFIG** | 主机 → 设备 | `[index:1]` |
| `0x0A` | **COMBO_CONFIG_DATA** | 设备 → 主机 | `[index:1][modifier:1][keycodes:6]` |
| `0x0B` | **GET_MACRO_CONFIG** | 主机 → 设备 | `[index:1]` |
| `0x0C` | **MACRO_CONFIG_DATA** | 设备 → 主机 | `[index:1][step_count:1][steps...]` |
| `0x0D` | **GET_AUTOCLICK_CONFIG** | 主机 → 设备 | `[index:1]` |
| `0x0E` | **AUTOCLICK_CONFIG_DATA** | 设备 → 主机 | `[index:1][type:1][count:1][interval:1][button:1][X:2][Y:2][scroll:1]` |
| `0x15` | **GET_WAKEUP_TIME** | 主机 → 设备 | 无 |
| `0x16` | **WAKEUP_TIME_DATA** | 设备 → 主机 | `[time:4]` |

> **说明：** 每个 GET 命令携带 index(0~9)，对应同类按键内的第 index+1 个。

### 3.4 语义标签

| 代码 | 名称 | 方向 | 说明 |
|------|------|------|------|
| `0x0F` | **GET_SUPPORTED_TAGS** | 主机 → 设备 | 请求设备支持的语义标签列表 |
| `0x10` | **SUPPORTED_TAGS** | 设备 → 主机 | 标签列表（无总数前缀，每包最多 25 个） |

**SUPPORTED_TAGS 响应格式：** `[tag_low:1][tag_high:1] ...`（每 2 字节一个 16 位 LE 标签 ID）

### 3.5 版本

| 代码 | 名称 | 方向 | 说明 |
|------|------|------|------|
| `0x11` | **GET_VERSION** | 主机 → 设备 | 请求固件版本信息 |
| `0x12` | **VERSION_DATA** | 设备 → 主机 | `[type:1][major:1][minor:1][patch:1][build:1]` |

**VERSION_DATA 字段：**
- `type`：0 = 通用版, 1 = 极速版
- `major.minor.patch.build`：版本号（如 `1.2.3.4`）


---

## 4. 各命令数据格式

### 4.1 SET_COMBO (0x06)

| 字段 | 长度 | 说明 |
|------|------|------|
| `button_id` | 1 | 全局按键 ID（0～29） |
| `modifier_mask` | 1 | 修饰键位掩码（见 §5.2） |
| `keycodes` | 6 | HID 按键用法 ID，固定 6 字节，未用时填 `0x00` |

设备端扫描非零键码作为有效序列。

### 4.2 SET_MACRO (0x07)

| 字段 | 长度 | 说明 |
|------|------|------|
| `button_id` | 1 | 全局按键 ID（0～29） |
| `step_count` | 1 | 宏步数（最大 `MAX_MACRO_STEPS` = 25） |
| `steps` | `step_count × 2` | 宏步骤数组 |

每步 2 字节：

| 子字段 | 长度 | 说明 |
|--------|------|------|
| `step_type` | 1 | 步骤类型（见 §5.3） |
| `data` | 1 | 键步 = HID 键码；修饰键步 = 位掩码；延时步 = 10ms 单位 |

**示例（3 步：按 A、释放 A、延迟 500ms）：**
```
[button_id] [0x03]
[0x00] [0x04]  ← KEY_DOWN, keycode=0x04 (A)
[0x01] [0x04]  ← KEY_UP,   keycode=0x04 (A)
[0x02] [0x32]  ← DELAY,    50 × 10ms = 500ms
```

### 4.3 SET_AUTOCLICK (0x08)

| 字段 | 长度 | 说明 |
|------|------|------|
| `button_id` | 1 | 全局按键 ID（20～29） |
| `type` | 1 | `0x00`=鼠标点击, `0x01`=按键点击 |
| `click_count` | 1 | 连击次数（0=无限） |
| `interval_10ms` | 1 | 点击间隔（10ms 单位） |
| `keycode` | 1 | 按键点击时的 HID 键码；鼠标点击时填鼠标按键号（0=左键,1=右键,2=中键） |
| `target_x_low` | 1 | 鼠标目标的 X 坐标低字节 |
| `target_x_high` | 1 | 鼠标目标的 X 坐标高字节（4096 绝对坐标系） |
| `target_y_low` | 1 | 鼠标目标的 Y 坐标低字节 |
| `target_y_high` | 1 | 鼠标目标的 Y 坐标高字节 |
| `scroll_value` | 1 | 滚轮值（正值=上滚，负值=下滚，0=不滚） |

> 鼠标点击模式下 `target_x` 和 `target_y` 构成 16 位 LE 坐标值，使用 4096 绝对坐标系。
> 按键点击模式下坐标和滚轮值无效，应填 0x00。

### 4.4 GET_COMBO_CONFIG (0x09) / COMBO_CONFIG_DATA (0x0A)

**请求：** `[index:1]`（index=0~9，同类按键内第 index+1 个）

**响应（COMBO_CONFIG_DATA = 0x0A）：**

| 字节偏移 | 字段 | 长度 | 说明 |
|---------|------|------|------|
| 0 | `index` | 1 | 同类内索引（0～9），按键 ID = index |
| 1 | `modifier_mask` | 1 | 修饰键位掩码 |
| 2～7 | `keycodes` | 6 | HID 键码，未用填 0x00 |

### 4.5 GET_MACRO_CONFIG (0x0B) / MACRO_CONFIG_DATA (0x0C)

**请求：** `[index:1]`

**响应（MACRO_CONFIG_DATA = 0x0C）：**

| 字节偏移 | 字段 | 长度 | 说明 |
|---------|------|------|------|
| 0 | `index` | 1 | 同类内索引（0～9），按键 ID = 10 + index |
| 1 | `step_count` | 1 | 步骤数 |
| 2+ | `steps` | `step_count × 2` | 每步 `[step_type:1][data:1]` |

### 4.6 GET_AUTOCLICK_CONFIG (0x0D) / AUTOCLICK_CONFIG_DATA (0x0E)

**请求：** `[index:1]`

**响应（AUTOCLICK_CONFIG_DATA = 0x0E）：**

| 字节偏移 | 字段 | 长度 | 说明 |
|---------|------|------|------|
| 0 | `index` | 1 | 同类内索引（0～9），按键 ID = 20 + index |
| 1 | `type` | 1 | `0x00`=鼠标, `0x01`=按键 |
| 2 | `click_count` | 1 | 连击次数（0=无限） |
| 3 | `interval` | 1 | 间隔（10ms 单位） |
| 4 | `button` | 1 | 鼠标按键号或 HID 键码 |
| 5 | `coord_x_low` | 1 | X 坐标低字节 |
| 6 | `coord_x_high` | 1 | X 坐标高字节 |
| 7 | `coord_y_low` | 1 | Y 坐标低字节 |
| 8 | `coord_y_high` | 1 | Y 坐标高字节 |
| 9 | `scroll` | 1 | 滚轮值（8 位有符号） |

### 4.7 SET_MODE (0x05)

| 字段 | 长度 | 说明 |
|------|------|------|
| `mode` | 1 | 设备模式 |
| `sub_data` | 变长 | 模式相关子数据 |

### 4.8 ACK (0x13)

| 字段 | 长度 | 说明 |
|------|------|------|
| `orig_type` | 1 | 被确认的原始命令类型 |
| `0x00` | 1 | 固定填充 |

### 4.9 NACK (0x14)

| 字段 | 长度 | 说明 |
|------|------|------|
| `orig_type` | 1 | 被拒绝的原始命令类型 |
| `error_code` | 1 | 错误码（见 §6） |

---

## 5. 枚举常量

### 5.1 全局按键 ID 映射

| ID 范围 | 类型 | CMD（GET） | CMD（DATA） | SET CMD |
|---------|------|-----------|------------|---------|
| 0～9 | 组合键 | `GET_COMBO_CONFIG(0x09)` | `COMBO_CONFIG_DATA(0x0A)` | `SET_COMBO(0x06)` |
| 10～19 | 宏 | `GET_MACRO_CONFIG(0x0B)` | `MACRO_CONFIG_DATA(0x0C)` | `SET_MACRO(0x07)` |
| 20～29 | 自动点击 | `GET_AUTOCLICK_CONFIG(0x0D)` | `AUTOCLICK_CONFIG_DATA(0x0E)` | `SET_AUTOCLICK(0x08)` |

同类内局部 index = `button_id - class_base_id`。

### 5.2 修饰键位掩码

| 值 | 常量 | 说明 |
|----|------|------|
| `0x00` | HID_MOD_NONE | 无 |
| `0x01` | HID_MOD_LCTRL | 左 Ctrl |
| `0x02` | HID_MOD_LSHIFT | 左 Shift |
| `0x04` | HID_MOD_LALT | 左 Alt |
| `0x08` | HID_MOD_LGUI | 左 Win/Command |
| `0x10` | HID_MOD_RCTRL | 右 Ctrl |
| `0x20` | HID_MOD_RSHIFT | 右 Shift |
| `0x40` | HID_MOD_RALT | 右 Alt |
| `0x80` | HID_MOD_RGUI | 右 Win/Command |

### 5.3 宏步骤类型

| 值 | 名称 | 说明 |
|----|------|------|
| `0x00` | MACRO_KEY_DOWN | 普通按键按下，data = HID 键码 |
| `0x01` | MACRO_KEY_UP | 普通按键释放，data = HID 键码 |
| `0x02` | MACRO_DELAY | 延时，data = 10ms 单位值（0～255 → 0～2550ms） |
| `0x03` | MACRO_MOD_DOWN | 修饰键按下，data = 修饰键位掩码（见 §5.2） |
| `0x04` | MACRO_MOD_UP | 修饰键释放，data = 修饰键位掩码（见 §5.2） |

---

## 6. 错误码（NACK）

| 值 | 常量 | 说明 |
|----|------|------|
| `0x01` | NACK_INVALID_BUTTON | 无效的按键 ID |
| `0x02` | NACK_INVALID_DATA | 无效的数据格式 |
| `0x03` | NACK_BUSY | 设备忙 |
| `0x04` | NACK_UNKNOWN_CMD | 未知命令 |

---

## 7. 系统常量

| 常量 | 值 | 说明 |
|------|----|------|
| `MAX_BUTTONS` | 50 | 最大存储按键数量 |
| `BUTTONS_PER_CATEGORY` | 10 | 每类按键数量 |
| `MAX_FRAME_DATA` | 255 | 最大帧数据长度（LEN 字段上限） |
| `MAX_COMBO_KEYS` | 6 | 单个组合键的最大键码数 |
| `MAX_MACRO_STEPS` | 25 | 单个宏的最大步骤数 |
| `HID_PAYLOAD_MAX` | 62 | HID 报告最大有效载荷 |
| `TAG_PACKET_MAX` | 25 | 每包最大语义标签数 |
| `CMD_GET_CONFIG` | 0x06 | (已废弃) 旧版通用配置请求 |
| `CMD_CONFIG_DATA` | 0x12 | (已废弃) 旧版通用配置响应 |

---

## 8. 文件配置序列化格式（.vcc 文件）

导入/导出的 `.vcc` 二进制文件格式：

| 偏移 | 长度 | 字段 | 说明 |
|------|------|------|------|
| 0 | 1 | Magic0 | `'V'` (0x56) |
| 1 | 1 | Magic1 | `'C'` (0x43) |
| 2 | 1 | Version | 版本号，当前为 `0x02` |
| 3 | 1 | Count | 按键数量 |
| 4+ | 变长 | 按键数据 | 每个按键按以下结构编码 |

每个按键数据编码：`[button_id:1] [action_type:1] [flags:1] [附加数据...]`

- `flags` 字节 Bit 0: `enabled`（1=启用）
- 附加数据取决于 action_type：

| 类型 | 附加数据 |
|------|----------|
| DISABLED (0x00) | 无 |
| COMBO (0x01) | `[modifier_mask:1][keycodes:6]` |
| MACRO (0x02) | `[step_count:1]` + 每步 `[step_type:1][keycode:1]` |
| AUTO_CLICK (0x03) | `[type:1][click_count:1][interval_10ms:1]` |

---

## 9. 通信流程示例

### 初始化连接（程序启动后自动执行）

```
主机: 延迟 200ms → GET_COMBO_CONFIG index=0
主机: 延迟 200ms → GET_COMBO_CONFIG index=1
... 共 30 次（10 combo + 10 macro + 10 autoclisk）
设备: 每次返回对应 COMBO/MACRO/AUTOCLICK_CONFIG_DATA

主机: 延迟 300ms → GET_STATUS
设备: → STATUS_DATA

主机: 延迟 400ms → GET_VERSION
设备: → VERSION_DATA
```

### 读取单个按键配置

```
主机 → 设备: [GET_COMBO_CONFIG] [0x05]          ← 请求第 6 个组合键
设备 → 主机: [COMBO_CONFIG_DATA] [0x05] [0x00] [0x00...]  ← 返回数据
```

### 发送组合键配置（Ctrl+C）

```
主机 → 设备: [SET_COMBO] [0x00] [0x01] [0x06] [0x00] [0x00] [0x00] [0x00] [0x00]
设备 → 主机: [ACK] [0x06] [0x00]
```

### 获取固件版本

```
主机 → 设备: [GET_VERSION]
设备 → 主机: [VERSION_DATA] [0x00] [0x01] [0x00] [0x00] [0x05]
              → 通用版，版本 1.0.0.5
```

### 获取支持的语义标签

```
主机 → 设备: [GET_SUPPORTED_TAGS]
设备 → 主机: [SUPPORTED_TAGS] [0x05] [0x00] [0x15] [0x00] [0x64] [0x00] ...
              → 标签 ID: 5, 21, 100, ...
```
