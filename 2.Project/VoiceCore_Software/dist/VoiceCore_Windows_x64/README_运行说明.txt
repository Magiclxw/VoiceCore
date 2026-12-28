VoiceCore 上位机运行说明
========================

版本：Release x64
适用系统：Windows 10 / Windows 11（64 位）

启动方式
--------
双击 VoiceCore.exe 启动。

本目录已包含：
- VoiceCore.exe
- Qt 6.11 运行库
- MinGW 运行库
- hidapi.dll
- env_config.json
- tools\VoiceCoreUpdateTool\UniOneUpdateTool.exe（固件升级工具）

不需要另外安装 Qt 或编译环境。

功能
----
- 设备状态与语音指令读取
- 语音指令组合键 / 宏 / 多媒体键配置
- 语音模式与自动点击模式配置
- 语音指令配置文件导入 / 导出（.vcv / .json）
- 设备固件版本读取与升级
- 云端固件构建：在“设置 → ☁ 云端构建”中上传 include / tools 目录，
  查看实时编译日志和中文指令，并直接下载 uni_app_release_update.bin

注意事项
--------
1. 设备需通过 USB 连接，并安装正常的 HID 驱动。
2. 首次使用会尝试自动连接上次使用的设备；也可以手动刷新设备列表。
3. env_config.json 用于办公/游戏环境名称配置，删除后会使用内置默认值。
4. 固件更新会启动 tools\VoiceCoreUpdateTool\UniOneUpdateTool.exe，请勿移动或删除 tools 文件夹。
5. 设置页勾选“开机自启”后，登录 Windows 会自动启动 VoiceCore；取消勾选即可关闭。
6. 如果 Windows 提示缺少 DLL，请确认解压时保留了本目录下的所有文件和子目录。

云端构建
--------
设置页点击“☁ 云端构建”，使用内置构建服务（无需密码；服务器地址不在界面显示）。
分别选择完整的 include 与 tools 目录后点击“上传并编译”；完成后可查看
实时日志、中文指令列表，并点击“下载固件”保存 uni_app_release_update.bin。
下载完成后会自动核对 SHA-256。点击“断开并清除”可立即清除服务器内存中的
固件与指令；关闭窗口后服务器会在空闲超时后自动清除。详见
docs\云端构建使用说明.md（源码工程内）。

开发平台
--------
云端构建窗口顶部集成三个开发平台入口（智能公元、安信可、云知声），
用于在线生成 include、tools 等构建文件。点击后使用独立的 Edge/Chrome
平台浏览器打开，平台下载自动保存到“平台下载目录”（默认：文档\
VoiceCorePlatforms，可通过“下载目录…”修改，“打开”查看）。
下载完成后点击“识别并填入”，程序会自动解压 ZIP 并把最新的
include / tools 填入上传目录，随后即可上传并编译。

配置文件
--------
语音指令配置文件扩展名为 .vcv 或 .json，可在“语音指令”页面通过“导出配置/导入配置”使用。
