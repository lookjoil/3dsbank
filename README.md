# Fast3DSBank

A fast, native 3DS mode Nintendo 3DS folder switcher & multi-slot game manager (3DSBank alternative) built with `libctru`.  
一款基于原生 3DS 模式（`libctru`）开发的高速 Nintendo 3DS 文件夹多槽位切换与跨槽位游戏管理器（原版 3DSBank 极速替代版）。

---

## English

### ✨ Features

- **Instant Startup & Switching (< 0.2s)**: Runs natively in 3DS ARM11 mode via `libctru` / `FSUSER`, completely eliminating the long FAT table scan delay caused by DSi-mode `libfat` whenever files are added or removed on large SD cards (64GB / 128GB+).
- **Bilingual UI (`[L]` Switch & Persistent Config)**: Supports both **Simplified Chinese** (default) and **English** interfaces rendered via the 3DS shared system font. Press **`[L]`** on the main slot screen to toggle languages on the fly—your choice is automatically saved to `sdmc:/3DSBank/3DSBank.ini` (`LANG = ZH` / `LANG = EN`).
- **100% Compatible with Original 3DSBank**: Directly reads and writes `sdmc:/3DSBank/3DSBank.ini` (`FOLDER_SLOT = X`) and manages `sdmc:/3DSBank/Slot1`, `Slot2`, ... (plus any custom-named slot folders). Starts cleanly with a single active `Slot1` on first launch and lets you add new slots one by one (`[Y]`) as needed.
- **Custom Slot Icons (`icon.png`) & One-Key Anemone3DS Theme Sync (`[R]`)**: Place an `icon.png` file inside any slot folder (e.g., `sdmc:/3DSBank/Slot2/icon.png`, or `sdmc:/Nintendo 3DS/icon.png` for the currently active slot) to display a 24x24 custom icon next to the slot name on the main screen (supports 8-bit grayscale, RGB, RGBA, and indexed PNGs, automatically scaled to 24x24). While highlighting the `[ACTIVE]` slot, press **`[R]`** to automatically detect the currently applied Anemone3DS theme in `sdmc:/Themes/` and copy/extract its `icon.png` (or `info.smdh` icon) into the active slot directory.
- **Per-Slot Game Viewer & Active Slot Manager (`[X]`)**:
  - Inspect installed titles inside any slot with 24x24 game icons, native Simplified/Traditional Chinese, Japanese, and English titles (rendered via the 3DS shared system font), full-width title display, and Title IDs + `+U` (Update) / `+D` (DLC) / `+Luma` (Luma title mods/patches) badges shown cleanly on the right side of the bottom info bar.
  - **4 Sorting Modes (`[L]`)**: In the active slot, cycle between **Recent** (by last played time from system activity log), **Name** (alphabetical), **ID** (displays 16-digit Title IDs in the list), and **Install** (by installation order, newest first).
  - **Direct Game Launch (`[A]`)**: Launch any installed title directly from the active slot list.
  - **Granular 6-Mode Uninstallation & Cleanup (`[X]`)**: Delete everything at once (`[X]`), delete base game & ticket only (`[Y]`), delete base game title only while keeping the ticket (`[A]`), or individually remove Updates (`[L]`), DLC (`[R]`), or Luma title files (`[SELECT]`, preserving `locale.txt`).
- **Global Multi-Slot Game Search & Master List (`[SELECT]`)**: Search across all slots at once via the native 3DS software keyboard (`swkbd`, automatically switches to standard IME with predictive input in Chinese mode, or ABC QWERTY layout in English mode) by game title or Title ID—or leave the search box empty and tap `Search` to view a complete master list of every game across all slots. Pressing `A` on a game from the active slot launches it directly; pressing `A` on a game from an inactive slot jumps back to the main screen with the cursor placed on its slot.
- **Fast Single-File Metadata Cache**: Automatically caches game titles (`sdmc:/3DSBank/titles.txt`) and packed 24x24 icons (`sdmc:/3DSBank/icons.dat`) when inspecting an active slot, enabling instant < 0.1s browsing and global searches across inactive slots afterward.
- **Safe & Auto-Reboot**: Includes conflict checks before renaming directories and automatically triggers a hardware reboot (`NS_RebootSystem`) to refresh the HOME Menu immediately.

### 📦 Installation

1. Download the latest `Fast3DSBank.cia` (and optionally `Fast3DSBank.3dsx`) from the Releases or Actions artifacts.
2. Copy `Fast3DSBank.cia` to your 3DS SD card and install it using FBI.
   - **Tip**: Since `UseOnSD` is enabled, if you want the Fast3DSBank icon to appear on the HOME Menu of every slot you create (`Slot1`, `Slot2`, ...), simply install `Fast3DSBank.cia` once inside each slot, or place `Fast3DSBank.3dsx` in `sdmc:/3ds/` to launch via the Homebrew Launcher.

### 🎨 Custom Slot Icons (`icon.png`)

You can customize the icon shown next to each slot on the main screen:
- **One-Key Theme Icon Sync (Active Slot)**: Highlight the `[ACTIVE]` slot on the main screen and press **`[R]`** (`[R]Icon`) to automatically copy the current Anemone3DS theme's `icon.png` (or convert its `info.smdh` icon to PNG) into `sdmc:/Nintendo 3DS/icon.png`, replacing any existing `icon.png`.
- **Manual Placement**:
  - **Inactive slots** (e.g., `Slot2`): Place `icon.png` at `sdmc:/3DSBank/Slot2/icon.png`.
  - **Currently active slot** (e.g., `Slot1`): Place `icon.png` at `sdmc:/Nintendo 3DS/icon.png` (it will automatically move with the folder when switching slots).
- Recommended size: `24x24` or `48x48` 8-bit PNG (any dimensions up to `1024x1024` are automatically scaled to `24x24`).

### 🎮 Controls & Usage

#### Main Slot Screen
- **D-Pad (Up / Down)**: Select target slot (`Slot1` is shown initially on first launch, along with any existing folders in `sdmc:/3DSBank/`).
- **Y**: Add one new empty slot at a time (`Slot2`, `Slot3`, ...).
- **L**: Toggle UI language between **Simplified Chinese** and **English**, and save the preference to `3DSBank.ini`.
- **A**: Swap `sdmc:/Nintendo 3DS` with the selected slot folder and automatically reboot into the new HOME Menu setup.
- **X**: View all installed games inside the highlighted slot.
- **R** *(shown when highlighting `[ACTIVE]`)*: Fetch the currently applied Anemone3DS theme icon from `sdmc:/Themes/` and save/overwrite `icon.png` in the active slot directory.
- **SELECT**: Open the 3DS software keyboard to search games across all slots (or leave empty and press `Search` to display the master list of all games on the SD card).
- **START**: Exit back to the HOME Menu without making changes.

#### Active Slot Game List (`[ACTIVE]`)
- **D-Pad (Up / Down) & D-Pad (Left / Right)**: Navigate games one by one or jump by page (6 items per page).
- **A**: Launch the selected game directly.
- **L**: Cycle sort mode (`Recent` → `Name` → `ID` → `Install`) and reset the cursor to the top.
- **X**: Enter delete confirmation for the selected game (dynamically displays available `+U`, `+D`, and `+Luma` badges & options):
  - **X**: Delete **Game + Updates + DLC + Tickets + Luma files** (preserves `locale.txt`).
  - **Y**: Delete **Base Game & Ticket only** (keeps Updates/DLC/Luma).
  - **A**: Delete **Base Game Title & Folder only** (keeps Ticket, Updates, DLC, and Luma files).
  - **L** *(shown when `+U` exists)*: Delete **Updates & Update Ticket only**.
  - **R** *(shown when `+D` exists)*: Delete **DLC & DLC Ticket only**.
  - **SELECT** (`[S]Luma`, *shown when `+Luma` files exist*): Clean **`sdmc:/luma/titles/<TitleID>/` files only** (preserves `locale.txt`).
  - **B**: Cancel deletion.
- **B**: Return to the main slot list.

#### Inactive Slot Game List & Global Search Results
- **D-Pad (Up / Down) & D-Pad (Left / Right)**: Navigate games one by one or jump by page (6 items per page).
- **A (in Global Search)**: If the selected game belongs to the currently active slot, launch it directly; otherwise, jump back to the main screen with the cursor automatically placed on the slot containing the game.
- **SELECT (in Global Search)**: Enter a new search keyword.
- **B**: Return to the main slot list.

### 🛠️ Building from Source

- **GitHub Actions (Recommended)**: Fork this repository and trigger the included `.github/workflows/build.yml` workflow to automatically compile `Fast3DSBank.cia` and `Fast3DSBank.3dsx` inside the official `devkitpro/devkitarm` container.
- **Local Build**: Requires `devkitARM`, `libctru`, and `makerom`. Run `make` in the project root to generate `.elf`, `.smdh`, and `.3dsx`, then package with `makerom` using `app.rsf` and `banner.bin`.
---

## 简体中文

### ✨ 项目特点

- **秒开秒切（0.2 秒内完成）**: 基于 3DS 原生 ARM11 模式（`libctru`）编写，彻底告别原版 3DSBank 因运行在 DSi 模式下、每次 SD 卡增减文件后 `libfat` 全盘重建缓存导致的漫长等待。
- **中英双语界面与配置记忆（`[L]` 键实时切换）**: 接入 3DS 原生系统共享字库渲染高清中文界面，默认启动为**简体中文**。在主界面按 **`[L]`** 键可随时在**简体中文**与**英文**之间无缝切换，当前语言偏好会自动写入 `sdmc:/3DSBank/3DSBank.ini`（`LANG = ZH` / `LANG = EN`）持久保存。
- **与原版 3DSBank 100% 双向兼容**: 完全沿用 `sdmc:/3DSBank/` 目录结构及 `3DSBank.ini`（`FOLDER_SLOT = X`）配置格式，首次运行默认仅显示当前激活的 `Slot1`（对应原有的 `Nintendo 3DS`），用户可根据实际游戏数量按需按 `Y` 键逐个添加新槽位（`Slot2`、`Slot3`...），并自动识别目录下所有自定义命名的文件夹。
- **自定义槽位图标（`icon.png`）与一键同步 Anemone3DS 主题图标（`[R]` 键）**: 支持在槽位文件夹内放置 `icon.png`（非激活槽位放在 `sdmc:/3DSBank/槽位名/icon.png`，当前激活槽位放在 `sdmc:/Nintendo 3DS/icon.png`），主界面槽位列表会自动在槽位名称左侧渲染 24×24 自定义图标（内置零依赖 PNG 解码器，支持灰度/RGB/RGBA 透明/调色板格式并自动缩放到 24×24）。当光标停留在当前 `[当前]` / `[ACTIVE]` 激活槽位时，按 **`[R]`** 键即可自动识别 `sdmc:/Themes/` 中正在使用的 Anemone3DS 主题，并将其 `icon.png`（或从 `info.smdh` 提取并生成 PNG）一键复制覆盖到当前槽位目录。
- **单槽位游戏浏览与激活槽位全功能管理（`[X]` 键）**:
  - 接入 3DS 原生系统共享字库与 24×24 游戏小图标直绘引擎，主列表完整展示任意槽位下已安装游戏的简中/繁中/日文/英文官方名称（长标题不被挤压截断），并在底部分割线下方 `ID:` 信息栏右侧醒目显示 16 位 Title ID 与 `+U`（升级补丁）/ `+D`（DLC）/ `+Luma`（Luma 汉化补丁/金手指等文件）状态标识。
  - **4 种排序切换（`[L]` 键）**: 在当前激活槽位中，支持在 **最近 / Recent**（读取系统游玩记录按最后游玩时间排序）、**名称 / Name**（按游戏名称字母排序）、**编号 / ID**（按 Title ID 排序并直接显示 Title ID）与 **安装 / Install**（按安装时间倒序排列，最新安装的排在最前面）之间循环切换。
  - **直接启动游戏（`[A]` 键）**: 在激活槽位列表中选中游戏按 `A` 即可直接跳转启动，无需退回桌面。
  - **六档精细化卸载与清理（`[X]` 键）**: 支持全套彻底删除（`[X]`）、仅删除游戏本体与 Ticket（`[Y]`）、仅删除游戏 Title 保留 Ticket（`[A]`），以及单独删除更新补丁（`[L]`）、单独删除 DLC（`[R]`）或单独清理 Luma 补丁目录（`[SELECT]`，自动保留 `locale.txt`）。
- **全局跨槽位搜游戏 & 全卡游戏总表（`[SELECT]` 键）**: 调用 3DS 系统原生软键盘（中文模式下自动启用标准系统输入法与联想输入，支持直接输入中文搜索；英文模式下使用 ABC 英文键盘），输入关键字（支持游戏名或 Title ID）即可一键检索该游戏存放在哪个槽位；输入框留空直接点 `搜索` 还能汇总列出全卡所有槽位的全部游戏总表。选中属于当前激活槽位的游戏按 `A` 可直接启动运行，选中其他槽位的游戏按 `A` 则自动定位到对应槽位。
- **单文件高速元数据缓存**: 在激活槽位查看游戏时，自动将游戏名称（`sdmc:/3DSBank/titles.txt`）与 24×24 图标打包写入单文件二进制缓存（`sdmc:/3DSBank/icons.dat`），后续浏览任何非激活槽位或全局搜索均可在 0.1 秒内秒开并完整显示图标与名称。
- **防呆保护与自动重启**: 重命名前自动检测目录冲突防止数据覆盖，切换完成后自动触发硬件软重启刷新 3DS 主界面图标（突破单卡 300 图标上限限制）。

### 📦 安装方法

1. 从本项目的 Releases（或 GitHub Actions 构建产物）下载最新的 `Fast3DSBank.cia`（建议同时下载 `Fast3DSBank.3dsx` 备用）。
2. 将 `Fast3DSBank.cia` 拷入 3DS SD 卡，使用 FBI 安装即可。
   - **跨槽位保留图标技巧**: 由于 CIA 安装在当前的 `Nintendo 3DS` 文件夹内，建议在切换到新建的其他槽位（如 `Slot2`、`Slot3`）后，也各用 FBI 安装一次该 CIA（体积仅几百 KB）；同时可将 `Fast3DSBank.3dsx` 放入 `sdmc:/3ds/` 目录作为 Homebrew Launcher 的永久备用入口。

### 🎨 自定义槽位图标（`icon.png`）

你可以为每个槽位设置专属图标，主界面列表会自动显示在槽位名称左侧：
- **一键同步当前主题图标（仅当前激活槽位可用）**: 在主界面将光标停留在 `[当前]` / `[ACTIVE]` 槽位上，按下 **`[R]`** 键（底部提示 `[R]图标` / `[R]Icon`），程序会自动比对 `sdmc:/Themes/` 下已解压的主题目录，将当前生效主题的 `icon.png`（若无则自动提取 `info.smdh` 图标生成 PNG）复制并覆盖保存到 `sdmc:/Nintendo 3DS/icon.png`（后续切换槽位时该图标会随文件夹一并迁移保留）。
- **手动放置图片**:
  - **非激活槽位**（如 `Slot2`）：将图片命名为 `icon.png` 并放入 `sdmc:/3DSBank/Slot2/icon.png`。
  - **当前激活槽位**（如 `Slot1`）：将图片命名为 `icon.png` 并放入 `sdmc:/Nintendo 3DS/icon.png`。
- **图片规格**：推荐 `24×24` 或 `48×48` 像素的 8 位 PNG 图片（最大支持 `1024×1024`，程序会自动缩放到 `24×24` 显示）。

### 🎮 按键说明与使用教程

#### 主界面（槽位列表）
- **十字键 上 / 下**: 移动黄色光标选择目标槽位（首次安装启动仅显示 `Slot1`，以及 `sdmc:/3DSBank/` 下已有的槽位文件夹）：
  - `[当前]` / `[ACTIVE]`（绿色）：当前正在使用的槽位（对应 `sdmc:/Nintendo 3DS`）。
  - `[就绪]` / `[READY]`（青色）：已存在于 `sdmc:/3DSBank/` 中的备用槽位。
  - `[新建]` / `[NEW]`（灰色）：刚按 `Y` 键添加的空白槽位，切换过去会自动初始化全新的桌面环境。
- **Y 键**: 按需每次新建 1 个顺延编号的空白槽位（如 `Slot2`、`Slot3`...）。
- **L 键**: 在**简体中文**与**英文**界面之间实时切换，并将设置保存到 `sdmc:/3DSBank/3DSBank.ini`。
- **A 键**: 立即将当前 `Nintendo 3DS` 备份回原槽位，并将目标槽位切换为新的 `Nintendo 3DS`，随后自动重启 3DS 生效。
- **X 键**: 查看当前光标选中槽位内已安装的所有游戏列表（首次在激活槽位打开时会自动构建图标与名称缓存）。
- **R 键** *（仅光标停留在 `[当前]` / `[ACTIVE]` 激活槽位时显示并生效）*: 自动识别 `sdmc:/Themes/` 中当前使用的 Anemone3DS 主题，并将其图标作为 `icon.png` 复制覆盖到当前激活槽位目录中，立即刷新列表缩略图。
- **SELECT 键**: 调出系统软键盘进行全局跨槽位搜索；若不输入任何字符直接点击 `搜索`，则列出全卡所有槽位的汇总游戏总表。
- **START 键**: 不做任何修改直接退出返回桌面。

#### 当前激活槽位游戏列表（`[当前]` / `[ACTIVE]`）
- **十字键 上 / 下 与 十字键 左 / 右**: 逐条浏览或按页（每页 6 项）快速翻页。
- **A 键**: 直接运行选中的游戏。
- **L 键**: 循环切换排序方式（`最近` → `名称` → `编号` → `安装`），并将光标重置到第一行。
- **X 键**: 进入选中游戏的删除确认状态（底部会动态检测并显示该游戏拥有的 `+U`、`+D`、`+Luma` 标识及对应单独清理快捷键）：
  - **X 键**: 删除 **游戏本体 + 更新补丁 + DLC + Ticket + Luma 文件夹**（自动保留 `locale.txt`）。
  - **Y 键**: **仅删除游戏本体及 Ticket**（保留更新补丁、DLC 与 Luma 配置）。
  - **A 键**: **仅删除游戏 Title 与主体文件夹**（保留 Ticket、更新补丁、DLC 与 Luma 配置）。
  - **L 键** *（仅存在 `+U` 更新补丁时显示）*: **仅删除更新补丁及更新 Ticket**。
  - **R 键** *（仅存在 `+D` DLC 时显示）*: **仅删除 DLC 及 DLC Ticket**。
  - **SELECT 键**（底部提示 `[S]Luma`，*仅 `sdmc:/luma/titles/<TitleID>/` 下存在除 `locale.txt` 外的补丁/金手指文件时显示*）: **仅高速清理该游戏的 Luma 文件夹内容**（自动保留原 `locale.txt` 跨区设置）。
  - **B 键**: 取消删除操作。
- **B 键**: 返回主槽位列表。

#### 非激活槽位游戏列表与全局搜索结果界面
- **十字键 上 / 下 与 十字键 左 / 右**: 逐条浏览或按页（每页 6 项）快速翻页。
- **A 键（仅全局搜索模式）**: 若选中的游戏属于当前激活槽位，直接启动运行该游戏；若属于其他槽位，则自动返回主界面并将光标精准定位到该游戏所在的槽位（再按一次 `A` 即可立即切换过去）。
- **SELECT 键（仅全局搜索模式）**: 重新输入关键字进行搜索。
- **B 键**: 返回主槽位列表。

### 🛠️ 源码编译

- **云端自动编译**: Fork 本仓库后，在 `Actions` 选项卡中运行自带的 `Build Native Fast3DSBank CIA` 工作流，即可在官方 `devkitpro/devkitarm` 容器环境中自动生成 `Fast3DSBank.cia` 与 `Fast3DSBank.3dsx`。
- **本地编译**: 需配置 `devkitARM`、`libctru` 与 `makerom` 环境，在根目录执行 `make` 生成 `.elf` 与 `.smdh` 后，结合仓库内的 `app.rsf` 与 `banner.bin` 打包即可。

---

## ⚠️ Disclaimer / 免责声明

- Always keep regular backups of your `Nintendo 3DS` folder and important saves (e.g., via Checkpoint) before modifying SD card directories.  
- 在对 SD 卡核心目录进行批量切换或整理前，建议定期使用 Checkpoint 备份重要游戏存档。
