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

// 声明 libctru 内置的 8x8 默认字模数据
extern const u8 default_font_bin[];

// 保存放大后的 16x16 字模缓冲区 (256 个字符 * 每字符 32 字节)
static u8 bigFontGfx[256 * 32];

struct SlotItem {
    std::string folderName;
    bool exists;
};

// 将内置 8x8 字模长宽各放大 2 倍生成清晰的 16x16 大字体
void initBigConsole(PrintConsole* console) {
    memset(bigFontGfx, 0, sizeof(bigFontGfx));

    for (int ch = 0; ch < 256; ++ch) {
        const u8* src = default_font_bin + ch * 8;
        u8* dst = bigFontGfx + ch * 32;

        for (int y = 0; y < 8; ++y) {
            u8 row = src[y];
            u16 wideRow = 0;
            // 将水平 8 位像素拉伸为 16 位像素
            for (int x = 0; x < 8; ++x) {
                if (row & (1 << (7 - x))) {
                    wideRow |= (3 << ((7 - x) * 2));
                }
            }
            // libctru 16px 宽字体每行占 2 字节（左半 8px + 右半 8px），垂直方向复制两行
            u8 leftByte  = (wideRow >> 8) & 0xFF;
            u8 rightByte = wideRow & 0xFF;

            int dstY1 = y * 2;
            int dstY2 = y * 2 + 1;
            dst[dstY1 * 2]     = leftByte;
            dst[dstY1 * 2 + 1] = rightByte;
            dst[dstY2 * 2]     = leftByte;
            dst[dstY2 * 2 + 1] = rightByte;
        }
    }

    consoleInit(GFX_TOP, console);

    ConsoleFont font;
    font.gfx         = bigFontGfx;
    font.asciiOffset = 0;
    font.numChars    = 256;
    font.numColors   = 2;
    font.bpp         = 1;
    font.width       = 16; // 宽度放大 2 倍 (每行显示 25 个大字)
    font.height      = 16; // 高度放大 2 倍 (每屏显示 15 行大字)

    consoleSetFont(console, &font);
}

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

// 适配 25列 x 15行 大字屏幕的紧凑清晰排版
void drawUI(const std::vector<SlotItem>& slots, int cursor, const std::string& currentSlot, const std::string& statusMsg) {
    consoleClear();
    printf("\x1b[1;1H\x1b[36m== Fast3DSBank ==\x1b[0m\n");
    printf("Active: \x1b[32m%s\x1b[0m\n", currentSlot.c_str());
    printf("-------------------------\n");

    // 最多同屏显示 7 个槽位并支持上下滚动
    int maxVisible = 7;
    int startIdx = 0;
    if (cursor >= maxVisible) {
        startIdx = cursor - maxVisible + 1;
    }
    int endIdx = std::min((int)slots.size(), startIdx + maxVisible);

    for (int i = startIdx; i < endIdx; ++i) {
        bool isSelected = (i == cursor);
        bool isCurrent  = (slots[i].folderName == currentSlot);

        printf("%s %-11s %s\n",
               isSelected ? "\x1b[33m>\x1b[0m" : " ",
               slots[i].folderName.c_str(),
               isCurrent ? "\x1b[32m[ACTIVE]\x1b[0m" : (slots[i].exists ? "[READY]" : "\x1b[90m[NEW]\x1b[0m"));
    }

    printf("-------------------------\n");
    printf("[A] Switch  [X] New Slot\n");
    printf("[START] Exit\n");
    if (!statusMsg.empty()) {
        printf("\x1b[31m%s\x1b[0m\n", statusMsg.c_str());
    }
}

int main(int argc, char* argv[]) {
    gfxInitDefault();

    PrintConsole topConsole;
    initBigConsole(&topConsole);

    gfxFlushBuffers();
    gfxSwapBuffers();
    gspWaitForVBlank();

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
    drawUI(slots, cursor, currentSlot, statusMsg);

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();

        if (kDown & KEY_START) {
            break;
        }

        if (kDown & KEY_UP) {
            cursor = (cursor - 1 + (int)slots.size()) % (int)slots.size();
            statusMsg.clear();
            drawUI(slots, cursor, currentSlot, statusMsg);
        } else if (kDown & KEY_DOWN) {
            cursor = (cursor + 1) % (int)slots.size();
            statusMsg.clear();
            drawUI(slots, cursor, currentSlot, statusMsg);
        } else if (kDown & KEY_X) {
            std::string newName = "Slot" + std::to_string(slots.size());
            slots.push_back({newName, false});
            cursor = (int)slots.size() - 1;
            statusMsg = "Added " + newName;
            drawUI(slots, cursor, currentSlot, statusMsg);
        } else if (kDown & KEY_A) {
            std::string target = slots[cursor].folderName;
            if (switchSlot(currentSlot, target, statusMsg)) {
                consoleClear();
                printf("\x1b[6;2H\x1b[32mSwitched to %s!\x1b[0m\n", target.c_str());
                printf("\x1b[8;2HRebooting 3DS...\n");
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
                drawUI(slots, cursor, currentSlot, statusMsg);
            }
        }

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    if (R_SUCCEEDED(nsRes)) {
        nsExit();
    }
    gfxExit();
    return 0;
}
