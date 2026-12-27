#include <3ds.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <sys/stat.h>
#include <dirent.h>

static const char* N3DS_DIR  = "sdmc:/Nintendo 3DS";
static const char* BANK_ROOT = "sdmc:/3DSBank";
static const char* INI_PATH  = "sdmc:/3DSBank/3DSBank.ini";

// libctru 内置 8x8 点阵字模
extern const u8 default_font_bin[];

struct SlotItem {
    std::string folderName;
    bool exists;
};

// ================= 2倍大字 (16x16 像素) 直接帧缓冲渲染引擎 =================
// 3DS 上屏分辨率为 400 (宽) x 240 (高)，采用 16x16 大字后每行可显示 25 个大字，共 15 行
static const int SCREEN_W   = 400;
static const int SCREEN_H   = 240;
static const int FONT_SCALE = 2;   // 2倍放大 (16x16 像素)
static const int CHAR_W     = 8 * FONT_SCALE;
static const int CHAR_H     = 8 * FONT_SCALE;

// RGB 颜色常量 (r, g, b)
struct Color {
    u8 r, g, b;
};

static const Color COL_BG      = { 18,  22,  30}; // 深蓝灰护眼背景
static const Color COL_WHITE   = {240, 240, 240}; // 亮白正文
static const Color COL_CYAN    = { 80, 220, 255}; // 青色标题
static const Color COL_GREEN   = { 80, 240, 120}; // 绿色激活状态
static const Color COL_YELLOW  = {255, 220,  60}; // 黄色光标高亮
static const Color COL_GRAY    = {140, 150, 165}; // 灰色提示文字
static const Color COL_RED     = {255,  90,  90}; // 红色错误提示
static const Color COL_SEL_BG  = { 40,  55,  80}; // 选中行背景条

void clearScreen(u8* fb, Color c) {
    for (int i = 0; i < SCREEN_W * SCREEN_H; ++i) {
        fb[i * 3 + 0] = c.b;
        fb[i * 3 + 1] = c.g;
        fb[i * 3 + 2] = c.r;
    }
}

void drawRect(u8* fb, int x, int y, int w, int h, Color c) {
    for (int dy = 0; dy < h; ++dy) {
        int py = y + dy;
        if (py < 0 || py >= SCREEN_H) continue;
        for (int dx = 0; dx < w; ++dx) {
            int px = x + dx;
            if (px < 0 || px >= SCREEN_W) continue;
            // 3DS 帧缓冲内存为逆时针旋转90度排布: index = px * 240 + (239 - py)
            int idx = (px * SCREEN_H + (SCREEN_H - 1 - py)) * 3;
            fb[idx + 0] = c.b;
            fb[idx + 1] = c.g;
            fb[idx + 2] = c.r;
        }
    }
}

void drawBigChar(u8* fb, int x, int y, char ch, Color c) {
    const u8* glyph = default_font_bin + ((unsigned char)ch) * 8;
    for (int row = 0; row < 8; ++row) {
        u8 bits = glyph[row];
        for (int col = 0; col < 8; ++col) {
            if (bits & (1 << (7 - col))) {
                drawRect(fb, x + col * FONT_SCALE, y + row * FONT_SCALE, FONT_SCALE, FONT_SCALE, c);
            }
        }
    }
}

void drawBigText(u8* fb, int x, int y, const std::string& text, Color c) {
    int curX = x;
    for (char ch : text) {
        if (curX + CHAR_W > SCREEN_W) break;
        drawBigChar(fb, curX, y, ch, c);
        curX += CHAR_W;
    }
}
// =========================================================================

bool dirExists(const char* path) {
    struct stat st;
    return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
}

void ensureDir(const char* path) {
    if (!dirExists(path)) {
        mkdir(path, 0777);
    }
}

std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::string readCurrentSlot() {
    FILE* f = fopen(INI_PATH, "r");
    if (!f) return "Slot0";

    char line[256];
    std::string current = "Slot0";
    while (fgets(line, sizeof(line), f)) {
        std::string str(line);
        size_t eqPos = str.find('=');
        if (eqPos == std::string::npos) continue;

        std::string key = trim(str.substr(0, eqPos));
        std::string val = trim(str.substr(eqPos + 1));

        if (key == "FOLDER_SLOT" && !val.empty()) {
            if (isdigit((unsigned char)val[0])) {
                current = "Slot" + val;
            } else {
                current = val;
            }
            break;
        } else if ((key == "CURRENT_SLOT" || key == "Slot") && !val.empty()) {
            current = val;
            break;
        }
    }
    fclose(f);
    return current;
}

void writeCurrentSlot(const std::string& slotName) {
    ensureDir(BANK_ROOT);
    FILE* f = fopen(INI_PATH, "w");
    if (!f) return;

    if (slotName.rfind("Slot", 0) == 0 && slotName.size() > 4) {
        std::string numPart = slotName.substr(4);
        fprintf(f, "[3DSBANK]\nFOLDER_SLOT = %s\n", numPart.c_str());
    } else {
        fprintf(f, "[3DSBANK]\nFOLDER_SLOT = %s\n", slotName.c_str());
    }
    fclose(f);
}

std::vector<SlotItem> getSlots(const std::string& currentSlot) {
    std::vector<SlotItem> list;
    ensureDir(BANK_ROOT);

    list.push_back({currentSlot, true});

    DIR* dir = opendir(BANK_ROOT);
    if (dir) {
        struct dirent* ent;
        while ((ent = readdir(dir)) != nullptr) {
            if (ent->d_name[0] == '.') continue;
            std::string name = ent->d_name;
            std::string fullPath = std::string(BANK_ROOT) + "/" + name;
            if (dirExists(fullPath.c_str()) && name != currentSlot) {
                list.push_back({name, true});
            }
        }
        closedir(dir);
    }

    for (int i = 0; i <= 4; ++i) {
        std::string defaultName = "Slot" + std::to_string(i);
        bool found = false;
        for (const auto& item : list) {
            if (item.folderName == defaultName) {
                found = true;
                break;
            }
        }
        if (!found) {
            list.push_back({defaultName, false});
        }
    }

    std::sort(list.begin(), list.end(), [](const SlotItem& a, const SlotItem& b) {
        return a.folderName < b.folderName;
    });

    return list;
}

bool switchSlot(const std::string& currentSlot, const std::string& targetSlot, std::string& errMsg) {
    if (currentSlot == targetSlot) {
        errMsg = "Already active!";
        return false;
    }

    std::string backupPath = std::string(BANK_ROOT) + "/" + currentSlot;
    std::string targetPath = std::string(BANK_ROOT) + "/" + targetSlot;

    if (dirExists(N3DS_DIR) && dirExists(backupPath.c_str())) {
        errMsg = "Conflict: " + currentSlot + " exists!";
        return false;
    }

    if (dirExists(N3DS_DIR)) {
        if (rename(N3DS_DIR, backupPath.c_str()) != 0) {
            errMsg = "Move failed -> " + currentSlot;
            return false;
        }
    }

    if (dirExists(targetPath.c_str())) {
        if (rename(targetPath.c_str(), N3DS_DIR) != 0) {
            rename(backupPath.c_str(), N3DS_DIR);
            errMsg = "Move failed -> N3DS";
            return false;
        }
    } else {
        ensureDir(N3DS_DIR);
    }

    writeCurrentSlot(targetSlot);
    return true;
}

void renderBigUI(const std::vector<SlotItem>& slots, int cursor, const std::string& currentSlot, const std::string& statusMsg) {
    u8* fb = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, nullptr, nullptr);
    clearScreen(fb, COL_BG);

    // 顶部标题栏 (Y = 8)
    drawBigText(fb, 12, 8, "Fast3DSBank", COL_CYAN);
    drawBigText(fb, 220, 8, "[" + currentSlot + "]", COL_GREEN);
    drawRect(fb, 10, 28, 380, 2, COL_GRAY);

    // 槽位列表区 (Y = 36 起，每行高度 22px，同屏清晰展示 6 行大字)
    int maxVisible = 6;
    int startIdx = 0;
    if (cursor >= maxVisible) {
        startIdx = cursor - maxVisible + 1;
    }
    int endIdx = std::min((int)slots.size(), startIdx + maxVisible);

    int rowY = 36;
    for (int i = startIdx; i < endIdx; ++i) {
        bool isSelected = (i == cursor);
        bool isCurrent  = (slots[i].folderName == currentSlot);

        if (isSelected) {
            drawRect(fb, 10, rowY - 2, 380, 20, COL_SEL_BG);
            drawBigText(fb, 14, rowY, ">", COL_YELLOW);
        }

        Color nameCol = isSelected ? COL_YELLOW : COL_WHITE;
        drawBigText(fb, 36, rowY, slots[i].folderName, nameCol);

        if (isCurrent) {
            drawBigText(fb, 240, rowY, "[ACTIVE]", COL_GREEN);
        } else if (slots[i].exists) {
            drawBigText(fb, 240, rowY, "[READY]", COL_CYAN);
        } else {
            drawBigText(fb, 240, rowY, "[NEW]", COL_GRAY);
        }

        rowY += 22;
    }

    // 底部操作提示栏 (Y = 174 起)
    drawRect(fb, 10, 172, 380, 2, COL_GRAY);
    drawBigText(fb, 12, 180, "[A]Switch [X]New [START]Exit", COL_WHITE);

    if (!statusMsg.empty()) {
        drawBigText(fb, 12, 206, statusMsg, COL_RED);
    }

    gfxFlushBuffers();
    gfxSwapBuffers();
}

int main(int argc, char* argv[]) {
    gfxInitDefault();
    gfxSetDoubleBuffering(GFX_TOP, true);

    Result nsRes = nsInit();

    std::string currentSlot = readCurrentSlot();
    std::vector<SlotItem> slots = getSlots(currentSlot);
    int cursor = 0;

    for (size_t i = 0; i < slots.size(); ++i) {
        if (slots[i].folderName == currentSlot) {
            cursor = (int)i;
            break;
        }
    }

    std::string statusMsg = "";
    renderBigUI(slots, cursor, currentSlot, statusMsg);

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();

        if (kDown & KEY_START) {
            break;
        }

        if (kDown & KEY_UP) {
            cursor = (cursor - 1 + (int)slots.size()) % (int)slots.size();
            statusMsg.clear();
            renderBigUI(slots, cursor, currentSlot, statusMsg);
        } else if (kDown & KEY_DOWN) {
            cursor = (cursor + 1) % (int)slots.size();
            statusMsg.clear();
            renderBigUI(slots, cursor, currentSlot, statusMsg);
        } else if (kDown & KEY_X) {
            std::string newName = "Slot" + std::to_string(slots.size());
            slots.push_back({newName, false});
            cursor = (int)slots.size() - 1;
            statusMsg = "Added " + newName;
            renderBigUI(slots, cursor, currentSlot, statusMsg);
        } else if (kDown & KEY_A) {
            std::string target = slots[cursor].folderName;
            if (switchSlot(currentSlot, target, statusMsg)) {
                u8* fb = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, nullptr, nullptr);
clearScreen(fb, COL_BG);
drawBigText(fb, 24, 90, "Switched to " + target + "!", COL_GREEN);
drawBigText(fb, 24, 125, "Rebooting 3DS...", COL_WHITE);
gfxFlushBuffers();
gfxSwapBuffers();
svcSleepThread(500000000ULL);
if (R_SUCCEEDED(nsRes)) {
NS_RebootSystem();
} else {
APT_HardwareResetAsync();
}
break;
} else {
renderBigUI(slots, cursor, currentSlot, statusMsg);
}
}
gspWaitForVBlank();
}
if (R_SUCCEEDED(nsRes)) {
nsExit();
}
gfxExit();
return 0;
}
