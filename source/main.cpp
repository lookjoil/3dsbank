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

struct SlotItem {
    std::string folderName;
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
    // 1. 优先初始化图形与控制台，确保立刻接管屏幕画面
    gfxInitDefault();
    consoleInit(GFX_TOP, nullptr);
    printf("Initializing Fast3DSBank...\n");
    gfxFlushBuffers();
    gfxSwapBuffers();
    gspWaitForVBlank();

    // 2. 初始化重启服务 (fsInit 已由 libctru 启动时自动完成，勿重复调用)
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
    if (R_FAILED(nsRes)) {
        statusMsg = "Warning: nsInit failed (reboot may require manual).";
    }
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

                if (R_SUCCEEDED(nsRes)) {
                    NS_RebootSystem();
                } else {
                    // 备用重启方式：通过 APT 硬件重置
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
