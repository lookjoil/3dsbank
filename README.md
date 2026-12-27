# Fast3DSBank

**A fast, native 3DS mode `Nintendo 3DS` folder switcher (3DSBank alternative) built with `libctru`.**  
**一款基于原生 3DS 模式（`libctru`）开发的高速 `Nintendo 3DS` 文件夹多槽位切换器（原版 3DSBank 极速替代版）。**

---

## English

### ✨ Features
- **Instant Startup & Switching (< 0.2s)**: Runs natively in 3DS ARM11 mode via `libctru` / `FSUSER`, completely eliminating the long FAT table scan delay caused by DSi-mode `libfat` whenever files are added or removed on large SD cards (64GB / 128GB+).
- **100% Compatible with Original 3DSBank**: Directly reads and writes `sdmc:/3DSBank/3DSBank.ini` (`FOLDER_SLOT = X`) and manages `sdmc:/3DSBank/Slot0` ~ `Slot4` (plus any custom-named slot folders).
- **Large, High-Contrast UI**: Features a custom `16x16` (2x scaled) framebuffer font renderer with color-coded status tags and highlight bars for effortless readability on the 3DS top screen.
- **Safe & Auto-Reboot**: Includes conflict checks before renaming directories and automatically triggers a hardware reboot (`NS_RebootSystem`) to refresh the HOME Menu immediately.

### 📦 Installation
1. Download the latest `Fast3DSBank.cia` (and optionally `Fast3DSBank.3dsx`) from the **Releases** or **Actions** artifacts.
2. Copy `Fast3DSBank.cia` to your 3DS SD card and install it using **FBI**.
   - *Tip*: Since `UseOnSD` is enabled, if you want the `Fast3DSBank` icon to appear on the HOME Menu of every slot (`Slot0` – `Slot4`), simply install `Fast3DSBank.cia` once inside each slot, or place `Fast3DSBank.3dsx` in `sdmc:/3ds/` to launch via the Homebrew Launcher.

### 🎮 Controls & Usage
1. Launch **Fast3DSBank** from the 3DS HOME Menu or Homebrew Launcher.
2. Use the **D-Pad (`Up` / `Down`)** to select your target slot (`Slot0`, `Slot1`, `Slot2`, `Slot3`, `Slot4`, etc.).
3. Press **`A`** to swap `sdmc:/Nintendo 3DS` with the selected slot folder; the console will automatically reboot into the new HOME Menu setup.
4. Press **`X`** to append a new empty slot (`Slot5`, `Slot6`, ...).
5. Press **`START`** to exit back to the HOME Menu without making changes.

### 🛠️ Building from Source
- **GitHub Actions (Recommended)**: Fork this repository and trigger the included `.github/workflows/build.yml` workflow to automatically compile `Fast3DSBank.cia` and `Fast3DSBank.3dsx` inside the official `devkitpro/devkitarm` container.
- **Local Build**: Requires `devkitARM`, `libctru`, and `makerom`. Run `make` in the project root to generate `.elf`, `.smdh`, and `.3dsx`, then package with `makerom` using `app.rsf` and `banner.bin`.

---

## 简体中文

### ✨ 项目特点
- **秒开秒切（0.2 秒内完成）**：基于 3DS 原生 ARM11 模式（`libctru`）编写，彻底告别原版 3DSBank 因运行在 DSi 模式下、每次 SD 卡增减文件后 `libfat` 全盘重建缓存导致的漫长等待。
- **与原版 3DSBank 100% 双向兼容**：完全沿用 `sdmc:/3DSBank/` 目录结构及 `3DSBank.ini`（`FOLDER_SLOT = X`）配置格式，默认支持 `Slot0` ～ `Slot4` 共 5 个标准槽位，并自动识别目录下所有自定义命名的文件夹。
- **2 倍大字护眼界面**：内置 `16×16` 像素双倍放大点阵字库直绘引擎，搭配深色护眼背景、高亮选中条与彩色状态标签（`[ACTIVE]` / `[READY]` / `[NEW]`），在 3DS 屏幕上清晰醒目。
- **防呆保护与自动重启**：重命名前自动检测目录冲突防止数据覆盖，切换完成后自动触发硬件软重启刷新 3DS 主界面图标（突破单卡 300 图标上限限制）。

### 📦 安装方法
1. 从本项目的 **Releases**（或 GitHub Actions 构建产物）下载最新的 `Fast3DSBank.cia`（建议同时下载 `Fast3DSBank.3dsx` 备用）。
2. 将 `Fast3DSBank.cia` 拷入 3DS SD 卡，使用 **FBI** 安装即可。
   - **跨槽位保留图标技巧**：由于 CIA 安装在当前的 `Nintendo 3DS` 文件夹内，建议在切换到其他槽位（`Slot1` ～ `Slot4`）后，也各用 FBI 安装一次该 CIA（体积仅几百 KB）；同时可将 `Fast3DSBank.3dsx` 放入 `sdmc:/3ds/` 目录作为 Homebrew Launcher 的永久备用入口。

### 🎮 按键说明与使用教程
1. 在 3DS 桌面点击 **Fast3DSBank** 图标启动（或通过 Homebrew Launcher 运行）。
2. 使用 **十字键 `上` / `下`** 移动黄色光标选择目标槽位：
   - **`[ACTIVE]`（绿色）**：当前正在使用的槽位（对应 `sdmc:/Nintendo 3DS`）。
   - **`[READY]`（青色）**：已存在于 `sdmc:/3DSBank/` 中的备用槽位。
   - **`[NEW]`（灰色）**：尚未创建的空白槽位，切换过去会自动初始化全新的桌面环境。
3. 按 **`A` 键**：立即将当前 `Nintendo 3DS` 备份回原槽位，并将目标槽位切换为新的 `Nintendo 3DS`，随后自动重启 3DS 生效。
4. 按 **`X` 键**：在列表末尾新建顺延编号的空白槽位（如 `Slot5`、`Slot6`...）。
5. 按 **`START` 键**：不做任何修改直接退出返回桌面。

### 🛠️ 源码编译
- **云端自动编译**：Fork 本仓库后，在 **Actions** 选项卡中运行自带的 `Build Native Fast3DSBank CIA` 工作流，即可在官方 `devkitpro/devkitarm` 容器环境中自动生成 `Fast3DSBank.cia` 与 `Fast3DSBank.3dsx`。
- **本地编译**：需配置 `devkitARM`、`libctru` 与 `makerom` 环境，在根目录执行 `make` 生成 `.elf` 与 `.smdh` 后，结合仓库内的 `app.rsf` 与 `banner.bin` 打包即可。

---

## ⚠️ Disclaimer / 免责声明
- Always keep regular backups of your `Nintendo 3DS` folder and important saves (e.g., via Checkpoint) before modifying SD card directories.
- 在对 SD 卡核心目录进行批量切换或整理前，建议定期使用 Checkpoint 备份重要游戏存档。
