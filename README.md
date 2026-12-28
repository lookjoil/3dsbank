
Fast3DSBank

A fast, native 3DS mode Nintendo 3DS folder switcher & multi-slot game manager (3DSBank alternative) built with libctru.
一款基于原生 3DS 模式（libctru）开发的高速 Nintendo 3DS 文件夹多槽位切换与跨槽位游戏检索器（原版 3DSBank 极速替代版）。

English


✨ Features

• Instant Startup & Switching (< 0.2s): Runs natively in 3DS ARM11 mode via libctru / FSUSER, completely eliminating the long FAT table scan delay caused by DSi-mode libfat whenever files are added or removed on large SD cards (64GB / 128GB+).
• 100% Compatible with Original 3DSBank: Directly reads and writes sdmc:/3DSBank/3DSBank.ini (FOLDER_SLOT = X) and manages sdmc:/3DSBank/Slot0 ~ Slot4 (plus any custom-named slot folders).
• Per-Slot Game Viewer ([X]): Inspect installed titles inside any slot with 24x24 game icons, native Simplified/Traditional Chinese, Japanese, and English titles (rendered via the 3DS shared system font), Title IDs, and +U (Update) / +D (DLC) badges.
• Global Multi-Slot Game Search & Master List ([SELECT]): Search across all slots at once via the native 3DS software keyboard (swkbd) by game title or Title ID—or leave the search box empty and tap Search to view a complete master list of every game across all slots. Select any result and press A to jump directly to its slot.
• Fast Single-File Metadata Cache: Automatically caches game titles (sdmc:/3DSBank/titles.txt) and packed 24x24 icons (sdmc:/3DSBank/icons.dat) when inspecting an active slot, enabling instant < 0.1s browsing and global searches across inactive slots afterward.
• Safe & Auto-Reboot: Includes conflict checks before renaming directories and automatically triggers a hardware reboot (NS_RebootSystem) to refresh the HOME Menu immediately.

📦 Installation

1. Download the latest Fast3DSBank.cia (and optionally Fast3DSBank.3dsx) from the Releases or Actions artifacts.
2. Copy Fast3DSBank.cia to your 3DS SD card and install it using FBI.
	• Tip: Since UseOnSD is enabled, if you want the Fast3DSBank icon to appear on the HOME Menu of every slot (Slot0 – Slot4), simply install Fast3DSBank.cia once inside each slot, or place Fast3DSBank.3dsx in sdmc:/3ds/ to launch via the Homebrew Launcher.

🎮 Controls & Usage


Main Slot Screen

• D-Pad (Up / Down): Select target slot (Slot0, Slot1, Slot2, Slot3, Slot4, etc.).
• A: Swap sdmc:/Nintendo 3DS with the selected slot folder and automatically reboot into the new HOME Menu setup.
• X: View all installed games inside the highlighted slot.
• SELECT: Open the 3DS software keyboard to search games across all slots (or leave empty and press Search to display the master list of all games on the SD card).
• Y: Append a new empty slot (Slot5, Slot6, ...).
• START: Exit back to the HOME Menu without making changes.

Slot Game List & Global Search Results

• D-Pad (Up / Down) & L / R: Navigate games one by one or jump by page (6 items per page).
• A (in Global Search): Jump back to the main screen with the cursor automatically placed on the slot containing the selected game.
• Y (in Global Search): Enter a new search keyword.
• B: Return to the main slot list.

🛠️ Building from Source

• GitHub Actions (Recommended): Fork this repository and trigger the included .github/workflows/build.yml workflow to automatically compile Fast3DSBank.cia and Fast3DSBank.3dsx inside the official devkitpro/devkitarm container.
• Local Build: Requires devkitARM, libctru, and makerom. Run make in the project root to generate .elf, .smdh, and .3dsx, then package with makerom using app.rsf and banner.bin.

简体中文


✨ 项目特点

• 秒开秒切（0.2 秒内完成）：基于 3DS 原生 ARM11 模式（libctru）编写，彻底告别原版 3DSBank 因运行在 DSi 模式下、每次 SD 卡增减文件后 libfat 全盘重建缓存导致的漫长等待。
• 与原版 3DSBank 100% 双向兼容：完全沿用 sdmc:/3DSBank/ 目录结构及 3DSBank.ini（FOLDER_SLOT = X）配置格式，默认支持 Slot0 ～ Slot4 共 5 个标准槽位，并自动识别目录下所有自定义命名的文件夹。
• 单槽位游戏列表浏览（[X] 键）：接入 3DS 原生系统共享字库与 24×24 游戏小图标直绘引擎，清晰展示任意槽位下已安装游戏的简中/繁中/日文/英文官方名称、16 位 Title ID 以及 +U（升级补丁）/ +D（DLC）状态标识。
• 全局跨槽位搜游戏 & 全卡游戏总表（[SELECT] 键）：调用 3DS 系统原生软键盘，输入关键字（支持游戏名或 Title ID）即可一键检索该游戏存放在哪个槽位；输入框留空直接点 Search 还能汇总列出全卡所有槽位的全部游戏总表，选中游戏按 A 即可自动定位到对应槽位。
• 单文件高速元数据缓存：在 [ACTIVE] 激活槽位查看游戏时，自动将游戏名称（sdmc:/3DSBank/titles.txt）与 24×24 图标打包写入单文件二进制缓存（sdmc:/3DSBank/icons.dat），后续浏览任何非激活槽位或全局搜索均可在 0.1 秒内秒开并完整显示图标与名称。
• 防呆保护与自动重启：重命名前自动检测目录冲突防止数据覆盖，切换完成后自动触发硬件软重启刷新 3DS 主界面图标（突破单卡 300 图标上限限制）。

📦 安装方法

1. 从本项目的 Releases（或 GitHub Actions 构建产物）下载最新的 Fast3DSBank.cia（建议同时下载 Fast3DSBank.3dsx 备用）。
2. 将 Fast3DSBank.cia 拷入 3DS SD 卡，使用 FBI 安装即可。
	• 跨槽位保留图标技巧：由于 CIA 安装在当前的 Nintendo 3DS 文件夹内，建议在切换到其他槽位（Slot1 ～ Slot4）后，也各用 FBI 安装一次该 CIA（体积仅几百 KB）；同时可将 Fast3DSBank.3dsx 放入 sdmc:/3ds/ 目录作为 Homebrew Launcher 的永久备用入口。

🎮 按键说明与使用教程


主界面（槽位列表）

• 十字键 上 / 下：移动黄色光标选择目标槽位：
	• [ACTIVE]（绿色）：当前正在使用的槽位（对应 sdmc:/Nintendo 3DS）。
	• [READY]（青色）：已存在于 sdmc:/3DSBank/ 中的备用槽位。
	• [NEW]（灰色）：尚未创建的空白槽位，切换过去会自动初始化全新的桌面环境。
• A 键：立即将当前 Nintendo 3DS 备份回原槽位，并将目标槽位切换为新的 Nintendo 3DS，随后自动重启 3DS 生效。
• X 键：查看当前光标选中槽位内已安装的所有游戏列表（首次在激活槽位打开时会自动构建图标与名称缓存）。
• SELECT 键：调出系统软键盘进行全局跨槽位搜索；若不输入任何字符直接点击 Search，则列出全卡所有槽位的汇总游戏总表。
• Y 键：在列表末尾新建顺延编号的空白槽位（如 Slot5、Slot6...）。
• START 键：不做任何修改直接退出返回桌面。

游戏列表与全局搜索结果界面

• 十字键 上 / 下 与 L / R 键：逐条浏览或按页（每页 6 项）快速翻页。
• A 键（仅全局搜索模式）：自动返回主界面，并将光标精准定位到该游戏所在的槽位（再按一次 A 即可立即切换过去）。
• Y 键（仅全局搜索模式）：重新输入关键字进行搜索。
• B 键：返回主槽位列表。

🛠️ 源码编译

• 云端自动编译：Fork 本仓库后，在 Actions 选项卡中运行自带的 Build Native Fast3DSBank CIA 工作流，即可在官方 devkitpro/devkitarm 容器环境中自动生成 Fast3DSBank.cia 与 Fast3DSBank.3dsx。
• 本地编译：需配置 devkitARM、libctru 与 makerom 环境，在根目录执行 make 生成 .elf 与 .smdh 后，结合仓库内的 app.rsf 与 banner.bin 打包即可。

⚠️ Disclaimer / 免责声明

• Always keep regular backups of your Nintendo 3DS folder and important saves (e.g., via Checkpoint) before modifying SD card directories.
• 在对 SD 卡核心目录进行批量切换或整理前，建议定期使用 Checkpoint 备份重要游戏存档。
