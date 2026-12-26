#include <3ds.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <sys/stat.h>
#include <dirent.h>

static const char* N3DS_DIR      = "sdmc:/Nintendo 3DS";
static const char* BANK_ROOT     = "sdmc:/3DSBank";
static const char* INI_PATH      = "sdmc:/3DSBank/3DSBank.ini";

struct SlotItem {
    std::string folderName; // 例如: "Slot0" ~ "Slot4" 或自定义文件夹名
    bool exists;
};

bool dirExists(const char* path) {
    struct stat st;
    return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
}

void ensureDir(const char* path) {
    if (!dirExists(path)) {
        mkdir(path, 0777);
    }
}

// 默认起始槽位改为 Slot0，并兼容原版 3DSBank.ini 常见字段
std::string readCurrentSlot() {
    FILE* f = fopen(INI_PATH, "r");
    if (!f) return "Slot0";

    char line[256];
    std::string current = "Slot0";
    while (fgets(line, sizeof(line), f)) {
        char* p = strpbrk(line, "\r\n");
        if (p) *p = '\0';

        if (strncmp(line, "CURRENT_SLOT=", 13) == 0) {
            current = line + 13;
            break;
        } else if (strncmp(line, "Slot=", 5) == 0) {
            current = line + 5;
            break;
        } else if (strncmp(line, "CURRENT=", 8) == 0) {
            current = line + 8;
            break;
        }
    }
    fclose(f);
    return current.empty() ? "Slot0" : current;
}

void writeCurrentSlot(const std::string& slotName) {
    ensureDir(BANK_ROOT);
    FILE* f = fopen(INI_PATH, "w");
    if (!f) return;
    fprintf(f, "[3DSBANK]\nCURRENT_SLOT=%s\n", slotName.c_str());
    fclose(f);
}

// 扫描槽位并按 Slot0 -> Slot1 -> Slot2 -> Slot3 -> Slot4 顺序排列
std::vector<SlotItem> getSlots(const std::string& currentSlot) {
    std::vector<SlotItem> list;
    ensureDir(BANK_ROOT);

    // 1. 添加当前激活的槽位 (位于 sdmc:/Nintendo 3DS)
    list.push_back({currentSlot, true});

    // 2. 扫描 sdmc:/3DSBank/ 下的现有槽位文件夹 (Slot1 ~ Slot4 等)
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

    // 3. 补齐默认 Slot0 ~ Slot4 (共 5 个标准槽位)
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

    // 4. 按名称排序，保证界面始终按 Slot0, Slot1, Slot2, Slot3, Slot4 整齐排列
    std::sort(list.begin(), list.end(), [](const SlotItem& a, const SlotItem& b) {
        return a.folderName < b.folderName;
    });

    return list;
}

bool switchSlot(const std::string& currentSlot, const std::string& targetSlot, std::string& errMsg) {
    if (currentSlot == targetSlot) {
        errMsg = "Target slot is already active.";
        return false;
    }

    std::string backupPath = std::string(BANK_ROOT) + "/" + currentSlot;
    std::string targetPath = std::string(BANK_ROOT) + "/" + targetSlot;

    if (dirExists(N3DS_DIR) && dirExists(backupPath.c_str())) {
        errMsg = "Conflict: Both Nintendo 3DS and " + currentSlot + " exist!";
        return false;
    }

    if (dirExists(N3DS_DIR)) {
        if (rename(N3DS_DIR, backupPath.c_str()) != 0) {
            errMsg = "Failed to move Nintendo 3DS -> " + currentSlot;
            return false;
        }
    }

    if (dirExists(targetPath.c_str())) {
        if (rename(targetPath.c_str(), N3DS_DIR) != 0) {
            rename(backupPath.c_str(), N3DS_DIR);
            errMsg = "Failed to move " + targetSlot + " -> Nintendo 3DS";
            return false;
        }
    } else {
        ensureDir(N3DS_DIR);
    }

    writeCurrentSlot(targetSlot);
    return true;
}

void drawUI(const std::vector<SlotItem>& slots, int cursor, const std::string& currentSlot, const std::string& statusMsg) {
    consoleClear();
    printf("\x1b[1;1H\x1b[36m=== Fast3DSBank (Native libctru) ===\x1b[0m\n");
    printf("Active Slot : \x1b[32m%s\x1b[0m\n", currentSlot.c_str());
    printf("------------------------------------\n");

    for (size_t i = 0; i < slots.size(); ++i) {
        bool isSelected = ((int)i == cursor);
        bool isCurrent  = (slots[i].folderName == currentSlot);

        printf("%s %-16s %s\n",
               isSelected ? "\x1b[33m>\x1b[0m" : " ",
               slots[i].folderName.c_str(),
               isCurrent ? "\x1b[32m[ACTIVE]\x1b[0m" : (slots[i].exists ? "[READY]" : "\x1b[90m[NEW]\x1b[0m"));
    }

    printf("------------------------------------\n");
    printf("[UP/DOWN] Select   [A] Switch & Reboot\n");
    printf("[X] Create New Slot  [START] Exit\n\n");
    if (!statusMsg.empty()) {
        printf("\x1b[31m%s\x1b[0m\n", statusMsg.c_str());
    }
}

int main(int argc, char* argv[]) {
    gfxInitDefault();
    consoleInit(GFX_TOP, nullptr);

    fsInit();
    nsInit();

    std::string currentSlot = readCurrentSlot();
    std::vector<SlotItem> slots = getSlots(currentSlot);
    int cursor = 0;

    // 启动时默认将光标停在当前激活的槽位上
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
            // 顺延新建 Slot5, Slot6...
            std::string newName = "Slot" + std::to_string(slots.size());
            slots.push_back({newName, false});
            cursor = (int)slots.size() - 1;
            statusMsg = "Added " + newName + ". Press [A] to switch.";
            drawUI(slots, cursor, currentSlot, statusMsg);
        } else if (kDown & KEY_A) {
            std::string target = slots[cursor].folderName;
            if (switchSlot(currentSlot, target, statusMsg)) {
                consoleClear();
                printf("\x1b[10;5H\x1b[32mSwitched to %s! Rebooting 3DS...\x1b[0m\n", target.c_str());
                gfxFlushBuffers();
                gfxSwapBuffers();
                svcSleepThread(500000000ULL);

                NS_RebootSystem();
                break;
            } else {
                drawUI(slots, cursor, currentSlot, statusMsg);
            }
        }

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    nsExit();
    fsExit();
    gfxExit();
    return 0;
}
