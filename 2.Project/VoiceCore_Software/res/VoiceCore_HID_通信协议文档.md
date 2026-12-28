# VoiceCore HID 通信协议规范 V3

> 项目：VoiceCore（按键配置工具 + 语音指令管理）
> 协议栈：基于 USB HID 的定制帧格式  
> 最后更新：2026-10-31  
> V3 变更：移除帧头帧尾、CMD 重新按功能分组、类型独立的 GET/DATA 命令对、语义标签、固件版本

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
| 每包 TAG 数 | 25 | SUPPORTED_TAGS 响应每包最多 25 个 16 位标签 |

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

### 3.3 GET 配置对（主机 → 设备，设备 → 主机）

| 代码 | 名称 | 方向 | 数据请求/响应 |
|------|------|------|-------------|
| `0x09` | **GET_COMBO_CONFIG** | 主机 → 设备 | `[index:1]` |
| `0x0A` | **COMBO_CONFIG_DATA** | 设备 → 主机 | `[index:1][modifier:1][keycodes:6]` |
| `0x0B` | **GET_MACRO_CONFIG** | 主机 → 设备 | `[index:1]` |
| `0x0C` | **MACRO_CONFIG_DATA** | 设备 → 主机 | `[index:1][step_count:1][steps...]` |
| `0x0D` | **GET_AUTOCLICK_CONFIG** | 主机 → 设备 | `[index:1]` |
| `0x0E` | **AUTOCLICK_CONFIG_DATA** | 设备 → 主机 | `[index:1][type:1][count:1][interval:1][button:1][X:2][Y:2][scroll:1]` |

> **说明：** 每个 GET 命令携带 index(0~9)，对应同类按键内的第 index+1 个。
> 由于 CMD 本身已标识按键类型（combo/macro/autoclick），响应中无需 type 字段。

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

### 3.6 应答

| 代码 | 名称 | 方向 | 数据 |
|------|------|------|------|
| `0x13` | **ACK** | 设备 → 主机 | `[orig_type:1][0x00]` |
| `0x14` | **NACK** | 设备 → 主机 | `[orig_type:1][error_code:1]` |

### 3.7 睡眠超时

| 代码 | 名称 | 方向 | 说明 | 数据 |
|------|------|------|------|------|
| `0x15` | **GET_SLEEP_TIMEOUT** | 主机 → 设备 | 获取睡眠超时 | 无 |
| `0x16` | **SLEEP_TIMEOUT_DATA** | 设备 → 主机 | 返回睡眠超时值 | 4 字节 LE uint32_t (ms) |
| `0x17` | **SET_SLEEP_TIMEOUT** | 主机 → 设备 | 设置睡眠超时 | 4 字节 LE uint32_t (ms) |

### 3.8 开机密码

| 代码 | 名称 | 方向 | 说明 | 数据 |
|------|------|------|------|------|
| `0x18` | **SET_BOOT_PASSWORD** | 主机 → 设备 | 设置/清除开机密码 | `[len:1][data:len]` |

**开机密码数据格式：**
- `len`：密码 UTF-8 字节长度（0~20，0 表示清除密码/不启用）
- `data`：密码 UTF-8 数据（最大 20 字节）

### 3.9 固件更新倒计时

| 代码 | 名称 | 方向 | 说明 | 数据 |
|------|------|------|------|------|
| `0x19` | **SET_UPDATE_COUNTDOWN** | 主机 → 设备 | 设置固件更新倒计时，设备收到后开始倒计时并准备进入更新模式 | `[seconds:1]` |

**更新倒计时数据格式：**
- `seconds`：倒计时秒数，取值范围 1~60（超出范围由主机钳制到边界值）

> 主机在启动固件更新工具前发送该命令，设备应以 ACK 确认；倒计时结束后设备进入固件更新/升级模式。

### 3.10 显示模式

| 代码 | 名称 | 方向 | 说明 | 数据 |
|------|------|------|------|------|
| `0x1A` | **GET_DISPLAY_MODE** | 主机 → 设备 | 请求设备当前显示模式 | 无 |
| `0x1B` | **DISPLAY_MODE_DATA** | 设备 → 主机 | 返回当前显示模式 | `[mode:1]` |
| `0x1C` | **SET_DISPLAY_MODE** | 主机 → 设备 | 设置设备显示模式 | `[mode:1]` |

**显示模式取值：**

| 值 | 常量 | 说明 |
|----|------|------|
| `0x00` | DISPLAY_MODE_EMOJI | 表情模式 |
| `0x01` | DISPLAY_MODE_CLOCK | 时钟模式 |

### 3.11 时间同步

| 代码 | 名称 | 方向 | 说明 | 数据 |
|------|------|------|------|------|
| `0x1D` | **SET_TIME** | 主机 → 设备 | 设置设备当前时间（主机本地时间） | `[year:2][month:1][day:1][hour:1][minute:1][second:1]` |

**时间数据格式：**
- `year`：2 字节小端无符号整数，完整年份（如 2026 → `0x07EA`）
- `month`：1 字节，取值 1~12
- `day`：1 字节，取值 1~31
- `hour`：1 字节，取值 0~23
- `minute`：1 字节，取值 0~59
- `second`：1 字节，取值 0~59

> 主机在设备连接后自动发送该命令，用于同步设备时钟模式显示。设备应以 ACK 确认。

### 3.12 语音指令与自定义操作

| 代码 | 名称 | 方向 | 说明 | 数据 |
|------|------|------|------|------|
| `0x1E` | **GET_VOICE_COMMAND_COUNT** | 主机 → 设备 | 请求设备语音指令总数 | 无 |
| `0x1F` | **VOICE_COMMAND_COUNT_DATA** | 设备 → 主机 | 返回语音指令总数 | `[total:1]` |
| `0x20` | **GET_VOICE_COMMAND** | 主机 → 设备 | 按索引请求一条语音指令 | `[index:1]` |
| `0x21` | **VOICE_COMMAND_DATA** | 设备 → 主机 | 返回语音指令及操作类型 | `[index:1][total:1][action_type:1][cmd_len:1][cmd][asr_len:1][asr]` |
| `0x22` | **GET_VOICE_ACTION** | 主机 → 设备 | 查询某条语音指令的自定义操作 | `[index:1]` |
| `0x23` | **VOICE_ACTION_DATA** | 设备 → 主机 | 返回自定义操作记录 | `[index:1][len:1][record]` |
| `0x24` | **SET_VOICE_ACTION** | 主机 → 设备 | 设置某条语音指令的自定义操作 | `[index:1][len:1][record]` |

**字段说明：**
- `index`：`uni_nlu_content.h` 中 `g_nlu_content_str` 的下标（0 起）
- `total`：设备语音指令总数
- `action_type`：`0x00` 设备/开发者默认（可为空）、`0x01` 组合键、`0x02` 宏
- `cmd`：设备内部操作标识，如 `copy`、`paste`、`toKeepAwake`
- `asr`：识别词/语音指令文本（UTF-8）
- `record`：自定义操作记录，格式见 §4.13

> 主机连接后先读取总数和全部命令；对于 `action_type != 0` 的命令，再逐条
> `GET_VOICE_ACTION` 获取完整组合键/宏配置。用户编辑并确认后发送
> `SET_VOICE_ACTION`，设备保存到 Flash，识别时直接执行自定义组合键或宏。
>
> **默认动作：** 通用固件默认不包含普通语音指令的操作。执行顺序为：
> 模式过滤 → 主机保存的自定义组合键/宏 → 开发者在
> `voice_default_actions.c` 中注册的默认动作 → 无操作。
> 产品开发者可在该文件中按项目需求添加默认动作。
>
> **系统指令：** `wakeup_uni`（“小声你好”）和 `exitUni`（“再见”）不可配置，
> 其 `action_type` 固定为 `0`，设备应忽略对它们的 `SET_VOICE_ACTION`。
>
> **固定操作指令：** `toKeepAwake`（“保持唤醒模式”）和 `toAutoClick`
> （“自动点击模式”）的操作及模式归属固定，不参与用户自定义模式；
> 设备始终执行内置的保持唤醒/自动点击操作，也忽略对它们的
> `SET_VOICE_ACTION` 和模式触发指令设置。
>
> `inputPassword`（“解锁电脑”）为系统固定操作，不可自定义，
> 设备始终执行内置的解锁流程。

### 3.13 语音模式

| 代码 | 名称 | 方向 | 说明 | 数据 |
|------|------|------|------|------|
| `0x25` | **GET_VOICE_MODE_COUNT** | 主机 → 设备 | 请求模式总数 | 无 |
| `0x26` | **VOICE_MODE_COUNT_DATA** | 设备 → 主机 | 返回模式总数 | `[count:1]` |
| `0x27` | **GET_VOICE_MODE** | 主机 → 设备 | 按索引请求模式配置 | `[index:1]` |
| `0x28` | **VOICE_MODE_DATA** | 设备 → 主机 | 返回模式配置 | `[index:1][total:1][trigger:1][mask:8]` |
| `0x29` | **SET_VOICE_MODE** | 主机 → 设备 | 设置模式配置 | `[index:1][trigger:1][mask:8]` |
| `0x2A` | **SET_VOICE_MODE_COUNT** | 主机 → 设备 | 设置模式总数（0 = 不启用模式过滤） | `[count:1]` |
| `0x2B` | **GET_ACTIVE_VOICE_MODE** | 主机 → 设备 | 请求当前激活模式 | 无 |
| `0x2C` | **ACTIVE_VOICE_MODE_DATA** | 设备 → 主机 | 当前激活模式（模式切换时主动上报） | `[active:1][count:1]` |

**字段说明：**
- `trigger`：模式触发语音指令的 NLU 索引
- `mask`：8 字节小端位图，bit N = 指令 N 属于该模式
- `active`：当前激活模式索引（0 起）；`count = 0` 时无模式过滤
- 模式触发指令始终可用，说出后切换到该模式，且不执行其普通操作
- 有模式时，设备只执行当前模式 `mask` 中的指令；其他指令静默忽略
- 系统唤醒/退出指令不受模式限制

**示例：模式 0 由指令 4（“自动点击模式”）触发，只包含指令 2、3**
```
SET_VOICE_MODE:
29 0A 00 04 0C 00 00 00 00 00 00 00
        │  │  └── mask bit2/bit3 = 0x0C
        │  └───── trigger = 4
        └──────── mode index = 0
```

### 3.14 配置完成提示

| 代码 | 名称 | 方向 | 说明 | 数据 |
|------|------|------|------|------|
| `0x2D` | **CONFIG_SUCCESS** | 主机 → 设备 | 通知设备配置已完成 | 无 |

主机在一次配置保存成功后发送该命令，设备在屏幕上显示“配置成功”约 3 秒。
该命令不写入 Flash，仅用于界面反馈；适用于按键配置、语音动作、
语音模式、显示模式、休眠超时等配置。

### 3.15 长语音宏分片传输

语音指令宏最多 50 步。超过单帧容量时使用分片命令：

| 代码 | 名称 | 方向 | 数据 |
|------|------|------|------|
| `0x2E` | **VOICE_ACTION_CHUNK** | 主机 → 设备 | `[index:1][total:2][offset:2][len:1][data]` |
| `0x2F` | **VOICE_ACTION_CHUNK_DATA** | 设备 → 主机 | `[index:1][total:2][offset:2][len:1][data]` |
| `0x30` | **GET_VOICE_ACTION_CHUNK** | 主机 → 设备 | `[index:1][offset:2][len:2]` |

- `total`：完整语音动作记录长度
- `offset`：当前分片在记录中的偏移
- 单分片数据最大 48 字节
- 主机逐片发送/请求，设备按偏移重组后保存到 Flash
- 语音动作记录不超过 52 字节时仍使用 `SET_VOICE_ACTION` / `VOICE_ACTION_DATA`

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

### 4.10 SET_UPDATE_COUNTDOWN (0x19)

| 字段 | 长度 | 说明 |
|------|------|------|
| `seconds` | 1 | 更新倒计时秒数（1~60），设备收到后开始倒计时 |

> 主机在启动固件更新工具前发送该命令。设备倒计时结束后应进入固件更新模式；
> 若参数越界，设备可返回 `NACK_INVALID_DATA`。

### 4.11 GET_DISPLAY_MODE (0x1A) / DISPLAY_MODE_DATA (0x1B) / SET_DISPLAY_MODE (0x1C)

**GET 请求：** 无数据。

**DISPLAY_MODE_DATA / SET_DISPLAY_MODE：**

| 字段 | 长度 | 说明 |
|------|------|------|
| `mode` | 1 | 显示模式：`0x00`=表情模式，`0x01`=时钟模式 |

> 设备收到 SET 后应以 ACK 确认；返回 DATA 时使用当前生效的显示模式。
> 主机连接设备后自动发送 GET_DISPLAY_MODE 同步界面选项。

### 4.12 SET_TIME (0x1D)

| 字段 | 长度 | 说明 |
|------|------|------|
| `year` | 2 | 完整年份，小端 uint16（2026 → `EA 07`） |
| `month` | 1 | 月（1~12） |
| `day` | 1 | 日（1~31） |
| `hour` | 1 | 时（0~23） |
| `minute` | 1 | 分（0~59） |
| `second` | 1 | 秒（0~59） |

> 时间为主机本地时间，共 7 字节载荷。示例（2026-10-19 13:30:45）：
> ```
> 1D 07 EA 07 0A 13 0D 1E 2D
> ```

### 4.13 语音指令数据（0x1E ~ 0x24）

**VOICE_COMMAND_COUNT_DATA (0x1F)：**

| 字段 | 长度 | 说明 |
|------|------|------|
| `total` | 1 | 语音指令总数 |

**VOICE_COMMAND_DATA (0x21)：**

| 字段 | 长度 | 说明 |
|------|------|------|
| `index` | 1 | 指令索引（0 起） |
| `total` | 1 | 指令总数 |
| `action_type` | 1 | `0x00` 设备/开发者默认、`0x01` 组合键、`0x02` 宏 |
| `cmd_len` | 1 | `cmd` 字节长度 |
| `cmd` | `cmd_len` | 操作标识（ASCII，如 `copy`） |
| `asr_len` | 1 | `asr` 字节长度 |
| `asr` | `asr_len` | 识别词（UTF-8） |

**VOICE_ACTION_DATA (0x23) / SET_VOICE_ACTION (0x24)：**

| 字段 | 长度 | 说明 |
|------|------|------|
| `index` | 1 | 指令索引 |
| `len` | 1 | `record` 字节长度 |
| `record` | `len` | 自定义操作记录 |

**自定义操作记录格式：**

| type | 含义 | 记录内容 |
|------|------|----------|
| `0x00` | 默认 | `[0x00]`（长度 1，由设备/开发者默认动作决定，可为空） |
| `0x01` | 组合键 | `[0x01][modifier:1][key0..key5:6]`（长度 8） |
| `0x02` | 宏 | `[0x02][step_count:1][step_type:1][data:1] × step_count` |
| `0x03` | 多媒体键 | `[0x03][media_code:4]`（CH9329 32 位媒体码，小端） |

> 语音指令宏最大 `MAX_VOICE_MACRO_STEPS = 50` 步，记录最大 102 字节。
> 超过单帧容量时使用 §3.15 的分片命令上传/读取。

**多媒体键示例：**

| 功能 | media_code | 记录（十六进制） |
|------|------------|------------------|
| 打开计算器 | `0x02000004` | `03 04 00 00 02` |
| 打开邮箱 | `0x02000100` | `03 00 01 00 02` |
| 播放/暂停 | `0x02080000` | `03 00 00 08 02` |
| 音量+ | `0x02010000` | `03 00 00 01 02` |
| 静音 | `0x02040000` | `03 00 00 04 02` |

**示例：把“全选”设置为 Ctrl+A**
```
SET_VOICE_ACTION:
24 0A <index> 08 01 01 04 00 00 00 00 00
                    │  │  └── A (HID 0x04)
                    │  └───── 左 Ctrl (0x01)
                    └──────── 组合键类型
```

**示例：宏（按下 A → 延时 100ms → 松开 A）**
```
SET_VOICE_ACTION:
24 0A <index> 08 02 03 00 04 02 0A 01 04
                          │  │  │  │  │  │
                          │  │  │  │  │  └─ 松开 A
                          │  │  │  │  └──── 延时 10×10ms = 100ms
                          │  │  │  └─────── 按下 A
                          │  │  └────────── 步骤 0：按下
                          │  └───────────── 3 步
                          └──────────────── 宏类型
```

> `step_type` 与 §5.3 宏步骤类型一致：0=按下、1=松开、2=延时（10ms 单位）、
> 3=修饰键按下、4=修饰键松开。设备保存记录到 Flash；识别到该语音指令时直接执行。

> **自动点击模式：** 自动点击参数不使用语音动作记录，而是通过
> `SET_AUTOCLICK (0x08)` 保存到自动点击配置档 0；只有
> `toAutoClick`（“自动点击模式”）指令会读取并使用该配置。

### 4.14 语音模式数据（0x25 ~ 0x2C）

**VOICE_MODE_COUNT_DATA (0x26)：**

| 字段 | 长度 | 说明 |
|------|------|------|
| `count` | 1 | 模式总数，最大 8；0 = 不启用模式过滤 |

**VOICE_MODE_DATA (0x28)：**

| 字段 | 长度 | 说明 |
|------|------|------|
| `index` | 1 | 模式索引（0 起） |
| `total` | 1 | 模式总数 |
| `trigger` | 1 | 触发语音指令的 NLU 索引 |
| `mask` | 8 | 成员位图，bit N = 指令 N 属于该模式 |

**SET_VOICE_MODE (0x29)：**

| 字段 | 长度 | 说明 |
|------|------|------|
| `index` | 1 | 模式索引 |
| `trigger` | 1 | 触发语音指令的 NLU 索引 |
| `mask` | 8 | 成员位图 |

**ACTIVE_VOICE_MODE_DATA (0x2C)：**

| 字段 | 长度 | 说明 |
|------|------|------|
| `active` | 1 | 当前激活模式索引 |
| `count` | 1 | 模式总数；0 = 无模式过滤 |

> 主机先发送 `SET_VOICE_MODE_COUNT`，再逐个发送 `SET_VOICE_MODE`。
> 设备收到后保存到 Flash，将激活模式重置为 0，并通过
> `ACTIVE_VOICE_MODE_DATA` 主动上报当前模式。
> 模式切换时设备也会主动发送 `ACTIVE_VOICE_MODE_DATA`，上位机据此更新设备状态。

---

## 5. 枚举常量

### 5.1 全局按键 ID 映射

| ID 范围 | 类型 | CMD（GET） | CMD（DATA） | SET CMD |
|---------|------|-----------|------------|---------|
| 0～9 | 组合键 | `GET_COMBO_CONFIG(0x09)` | `COMBO_CONFIG_DATA(0x0A)` | `SET_COMBO(0x06)` |
| 10～19 | 宏 | `GET_MACRO_CONFIG(0x0B)` | `MACRO_CONFIG_DATA(0x0C)` | `SET_MACRO(0x07)` |
| 20～29 | 自动点击 | `GET_AUTOCLICK_CONFIG(0x0D)` | `AUTOCLICK_CONFIG_DATA(0x0E)` | `SET_AUTOCLICK(0x08)` |

同类内局部 index = `button_id - class_base_id`。

> **极速版设备（VERSION_EXPRESS）：** 每类仅支持 1 个配置，index 固定为 `0`
> （全局 ID 为 `0` / `10` / `20`）。主机连接后先读取 `GET_VERSION`，
> 极速版只请求这 3 个配置；通用版仍请求每类 10 个。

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
| `MAX_MACRO_STEPS` | 25 | 单个物理按键宏的最大步骤数 |
| `MAX_VOICE_MACRO_STEPS` | 50 | 单条语音指令宏的最大步骤数 |
| `HID_PAYLOAD_MAX` | 62 | HID 报告最大有效载荷 |
| `TAG_PACKET_MAX` | 25 | 每包最大语义标签数 |
| `UPDATE_COUNTDOWN_MIN` | 1 | 固件更新倒计时最小值（秒） |
| `UPDATE_COUNTDOWN_MAX` | 60 | 固件更新倒计时最大值（秒） |
| `DISPLAY_MODE_EMOJI` | `0x00` | 显示模式：表情 |
| `DISPLAY_MODE_CLOCK` | `0x01` | 显示模式：时钟 |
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
主机: 连接成功 → GET_SLEEP_TIMEOUT
设备: → SLEEP_TIMEOUT_DATA

主机: 延迟 50ms → GET_VERSION
设备: → VERSION_DATA
（主机根据版本决定每类读取的配置数量）

主机: 收到版本后 → 按键配置同步
  通用版: 共 30 次（每类 10 个，index 0~9）
  极速版: 共 3 次（每类 1 个，index = 0）
设备: 每次返回对应 COMBO/MACRO/AUTOCLICK_CONFIG_DATA

主机: 延迟 100ms → SET_TIME（当前本地时间，年/月/日/时/分/秒）
设备: → ACK

主机: 延迟 300ms → GET_STATUS
设备: → STATUS_DATA

主机: 延迟 500ms → GET_DISPLAY_MODE
设备: → DISPLAY_MODE_DATA

主机: 延迟 700ms → GET_VOICE_COMMAND_COUNT
设备: → VOICE_COMMAND_COUNT_DATA [total]
主机: 对 index = 0 .. total-1 逐条 → GET_VOICE_COMMAND [index]
设备: → VOICE_COMMAND_DATA（含 asr、cmd 与 action_type）
主机: 对 action_type != 0 的指令 → GET_VOICE_ACTION [index]
设备: → VOICE_ACTION_DATA（完整组合键/宏记录）

主机: 延迟 800ms → GET_VOICE_MODE_COUNT
设备: → VOICE_MODE_COUNT_DATA [count]
主机: 对 index = 0 .. count-1 逐条 → GET_VOICE_MODE [index]
设备: → VOICE_MODE_DATA（trigger + mask）

主机: 延迟 900ms → GET_ACTIVE_VOICE_MODE
设备: → ACTIVE_VOICE_MODE_DATA [active][count]
（之后设备每次模式切换都会主动发送 ACTIVE_VOICE_MODE_DATA）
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

### 错误响应

```
主机 → 设备: [SET_COMBO] [0x1E] [0x00] [0x00...]  ← button_id=30（越界）
设备 → 主机: [NACK] [0x06] [0x01]                   ← NACK_INVALID_BUTTON
```

---

## 10. 协议实现参考

协议由以下 C++ 类实现：

| 类 | 文件 | 作用 |
|---|------|------|
| `FrameBuilder` | `src/protocol/hidprotocol.h/.cpp` | 构建各命令的帧数据 |
| `FrameParser` | 同上 | 解析接收字节流，提取有效帧 |
| `ActionSerializer` | 同上 | 序列化/反序列化按键配置（.vcc 文件格式） |
| `HidManager` | `src/core/hidmanager.h/.cpp` | HID 设备管理与帧收发调度 |

**配置获取流程：**
1. 主机连接后先发送 `GET_VERSION`，根据 `VERSION_DATA.type` 判断设备类型
2. `HidManager::requestAllConfigs(perCategory)` 顺序发送 GET 请求：
   - 通用版：每类 10 个，共 30 个（index 0-9）
   - 极速版：每类 1 个，共 3 个（index 固定 0）
3. 每个 GET 请求使用对应的 CMD（combo=0x09, macro=0x0B, autoclisk=0x0D）
4. 设备回复对应的 DATA CMD（0x0A, 0x0C, 0x0E）
5. `HidManager` 根据 `frame.type` 分派到对应解析器
6. 解析后的 `KeyAction` 经 `configActionReceived` 信号发出

**语音指令枚举：**
1. `MainWindow` 在设备连接后发送 `GET_VOICE_COMMAND_COUNT`
2. 收到总数后按 index 逐条发送 `GET_VOICE_COMMAND`
3. 设备从 `uni_nlu_content.h` 的 `g_nlu_content_str` 提取 `asr`/`cmd`，附带操作类型返回
4. 对 `action_type != 0` 的指令发送 `GET_VOICE_ACTION`，读取完整组合键/宏记录
5. `VoiceCommandWidget` 显示指令表；点击“编辑”打开组合键/宏编辑器
6. 用户确认后发送 `SET_VOICE_ACTION`；设备按 `VA_XX` 键保存记录到 Flash
7. 设备识别到语音后，读取该指令的自定义记录：
   - 组合键：发送 modifier + 6 键码，延时后释放
   - 宏：按步骤执行按键按下/松开、修饰键、延时
   - 默认：执行原有 `s_update_mode` 内置操作

**语音模式：**
1. 主机发送 `GET_VOICE_MODE_COUNT`，再逐条 `GET_VOICE_MODE` 读取模式配置
2. `VoiceModeDialog` 允许用户为每个模式选择触发指令和成员指令
3. 保存时发送 `SET_VOICE_MODE_COUNT` + 每条 `SET_VOICE_MODE`
4. 设备保存到 Flash，并把激活模式重置为 0
5. 识别到模式触发指令时：
   - 切换激活模式
   - 主动发送 `ACTIVE_VOICE_MODE_DATA`
   - 不执行该指令的普通操作
6. 有模式时，仅执行当前模式成员位图中的指令；其他指令静默忽略
7. 上位机收到 `ACTIVE_VOICE_MODE_DATA` 后更新“设备状态”页的语音模式显示

**配置完成提示：**
1. 上位机完成一次配置保存后发送 `CONFIG_SUCCESS`
2. 固件不修改 Flash，仅向 UI 队列写入“配置成功”
3. 设备屏幕显示“配置成功”约 3 秒后恢复原界面

---

*文档依据 VoiceCore 项目源代码（`src/protocol/hidprotocol.h`、`src/core/hidmanager.h`）自动整理生成。*
