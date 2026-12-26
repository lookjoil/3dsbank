#include <3ds.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <dirent.h>

// 与原版 3DSBank 完全兼容的路径定义
static const char* N3DS_DIR      = "sdmc:/Nintendo 3DS";
static const char* BANK_ROOT     = "sdmc:/3DSBank";
static const char* INI_PATH      = "sdmc:/3DSBank/3DSBank.ini";

struct SlotItem {
    std::string folderName; // 例如: "Slot1" 或自定义文件夹名
    bool exists;
};

// 判断目录是否存在
bool dirExists(const char* path) {
    struct stat st;
    return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
}

// 递归创建目录
void ensureDir(const char* path) {
    if (!dirExists(path)) {
        mkdir(path, 0777);
    }
}

// 从 3DSBank.ini 读取当前激活的槽位名 (兼容原版 ini 格式)
std::string readCurrentSlot() {
    FILE* f = fopen(INI_PATH, "r");
    if (!f) return "Slot1";

    char line[256];
    std::string current = "Slot1";
    while (fgets(line, sizeof(line), f)) {
        // 去除换行符
        char* p = strpbrk(line, "\r\n");
        if (p) *p = '\0';

        // 匹配原版 3DSBank.ini 的 CURRENT_SLOT= 或 Slot= 字段
        if (strncmp(line, "CURRENT_SLOT=", 13) == 0) {
            current = line + 13;
            break;
        } else if (strncmp(line, "Slot=", 5) == 0) {
            current = line + 5;
            break;
        }
    }
    fclose(f);
    return current.empty() ? "Slot1" : current;
}

// 保存当前激活槽位到 3DSBank.ini
void writeCurrentSlot(const std::string& slotName) {
    ensureDir(BANK_ROOT);
    FILE* f = fopen(INI_PATH, "w");
    if (!f) return;
    fprintf(f, "[3DSBANK]\nCURRENT_SLOT=%s\n", slotName.c_str());
    fclose(f);
}

// 快速读取 sdmc:/3DSBank 下的第一层文件夹列表 (原生 FSUSER 极速读取，无全盘扫描)
std::vector<SlotItem> getSlots(const std::string& currentSlot) {
    std::vector<SlotItem> list;
    ensureDir(BANK_ROOT);

    // 1. 当前正在使用的槽位（实际物理路径在 sdmc:/Nintendo 3DS）
    list.push_back({currentSlot, true});

    // 2. 扫描 sdmc:/3DSBank/ 下的其他备用槽位目录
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

    // 3. 至少保证提供 Slot1 ~ Slot5 供新建切换
    for (int i = 1; i <= 5; ++i) {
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
    return list;
}

// 核心切换逻辑：原生 rename() 瞬间完成目录交换
bool switchSlot(const std::string& currentSlot, const std::string& targetSlot, std::string& errMsg) {
    if (currentSlot == targetSlot) {
        errMsg = "Target slot is already active.";
        return false;
    }

    std::string backupPath = std::string(BANK_ROOT) + "/" + currentSlot;
    std::string targetPath = std::string(BANK_ROOT) + "/" + targetSlot;

    // 防呆检查：如果备份目标已意外存在且当前 Nintendo 3DS 也存在，阻止覆盖以防数据丢失
    if (dirExists(N3DS_DIR) && dirExists(backupPath.c_str())) {
        errMsg = "Conflict: Both Nintendo 3DS and " + currentSlot + " exist!";
        return false;
    }

    // 第一步：把当前的 sdmc:/Nintendo 3DS 移回 sdmc:/3DSBank/<currentSlot>
    if (dirExists(N3DS_DIR)) {
        if (rename(N3DS_DIR, backupPath.c_str()) != 0) {
            errMsg = "Failed to move Nintendo 3DS -> " + currentSlot;
            return false;
        }
    }

    // 第二步：把目标槽位 sdmc:/3DSBank/<targetSlot> 移到 sdmc:/Nintendo 3DS
    // 如果目标槽位是全新的（尚未创建），则新建一个空 Nintendo 3DS 目录让系统自动初始化
    if (dirExists(targetPath.c_str())) {
        if (rename(targetPath.c_str(), N3DS_DIR) != 0) {
            // 回滚第一步
            rename(backupPath.c_str(), N3DS_DIR);
            errMsg = "Failed to move " + targetSlot + " -> Nintendo 3DS";
            return false;
        }
    } else {
        ensureDir(N3DS_DIR);
    }

    // 第三步：更新配置文件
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

    // 挂载并初始化原生 3DS SDMC 文件系统 (耗时 < 5ms)
    fsInit();
    nsInit();

    std::string currentSlot = readCurrentSlot();
    std::vector<SlotItem> slots = getSlots(currentSlot);
    int cursor = 0;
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
            // 新建一个顺延编号的空槽位
            std::string newName = "Slot" + std::to_string(slots.size() + 1);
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
                svcSleepThread(500000000ULL); // 停留 0.5 秒提示

                // 必须触发硬件软重启，3DS HOME 菜单才会重新加载新的 Nintendo 3DS 目录图标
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
