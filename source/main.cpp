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

struct GameItem {
    std::string titleIdLow;   // 8位十六进制文件夹名，如 00055d00
    std::string fullTitleId;  // 完整16位 Title ID，如 0004000000055D00
    std::string displayName;  // 游戏名称或 Title ID
    bool hasUpdate;           // 是否包含 0004000e 补丁
    bool hasDlc;              // 是否包含 0004008c DLC
};

// ================= 2倍大字 (16x16 像素) 直接帧缓冲渲染引擎 =================
static const int SCREEN_W   = 400;
static const int SCREEN_H   = 240;
static const int FONT_SCALE = 2;
static const int CHAR_W     = 8 * FONT_SCALE;
static const int CHAR_H     = 8 * FONT_SCALE;

struct Color {
    u8 r, g, b;
};

static const Color COL_BG      = { 18,  22,  30};
static const Color COL_WHITE   = {240, 240, 240};
static const Color COL_CYAN    = { 80, 220, 255};
static const Color COL_GREEN   = { 80, 240, 120};
static const Color COL_YELLOW  = {255, 220,  60};
static const Color COL_GRAY    = {140, 150, 165};
static const Color COL_RED     = {255,  90,  90};
static const Color COL_SEL_BG  = { 40,  55,  80};
static const Color COL_BOX_BG  = { 28,  36,  52};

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
            int idx = (px * SCREEN_H + (SCREEN_H - 1 - py)) * 3;
            fb[idx + 0] = c.b;
            fb[idx + 1] = c.g;
            fb[idx + 2] = c.r;
        }
    }
}

void drawBigChar(u8* fb, int x, int y, char ch, Color c) {
    unsigned char uch = (unsigned char)ch;
    if (uch < 32 || uch > 126) uch = '?';
    const u8* glyph = default_font_bin + uch * 8;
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
        if (curX + CHAR_W > SCREEN_W - 8) break;
        drawBigChar(fb, curX, y, ch, c);
        curX += CHAR_W;
    }
}
// =========================================================================2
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

std::string toUpperStr(std::string s) {
    for (char& c : s) c = (char)toupper((unsigned char)c);
    return s;
}

bool isHex32Name(const std::string& name) {
    if (name.size() != 32) return false;
    for (char c : name) {
        if (!isxdigit((unsigned char)c)) return false;
    }
    return true;
}

std::string getSlotRootPath(const std::string& slotName, const std::string& currentSlot) {
    if (slotName == currentSlot) {
        return N3DS_DIR;
    }
    return std::string(BANK_ROOT) + "/" + slotName;
}

// 查找包含游戏的 <ID0>/<ID1> 相对路径；若均无游戏则返回第一个有效的 <ID0>/<ID1>
std::string findId0Id1Subpath(const std::string& slotRoot) {
    DIR* d0 = opendir(slotRoot.c_str());
    if (!d0) return "";
    struct dirent* ent0;
    std::string fallbackSubpath = "";

    while ((ent0 = readdir(d0)) != nullptr) {
        std::string id0 = ent0->d_name;
        if (!isHex32Name(id0)) continue;
        std::string id0Path = slotRoot + "/" + id0;
        if (!dirExists(id0Path.c_str())) continue;

        DIR* d1 = opendir(id0Path.c_str());
        if (!d1) continue;
        struct dirent* ent1;
        while ((ent1 = readdir(d1)) != nullptr) {
            std::string id1 = ent1->d_name;
            if (!isHex32Name(id1)) continue;
            std::string id1Path = id0Path + "/" + id1;
            if (!dirExists(id1Path.c_str())) continue;

            std::string candidate = id0 + "/" + id1;
            if (fallbackSubpath.empty()) {
                fallbackSubpath = candidate;
            }

            std::string appDir = id1Path + "/title/00040000";
            DIR* dApp = opendir(appDir.c_str());
            if (dApp) {
                bool hasAnyGame = false;
                struct dirent* entApp;
                while ((entApp = readdir(dApp)) != nullptr) {
                    if (strlen(entApp->d_name) == 8) {
                        hasAnyGame = true;
                        break;
                    }
                }
                closedir(dApp);
                if (hasAnyGame) {
                    closedir(d1);
                    closedir(d0);
                    return candidate;
                }
            }
        }
        closedir(d1);
    }
    closedir(d0);
    return fallbackSubpath;
}

// 名称字典文件路径：用于跨槽位缓存游戏名称
static const char* TITLE_CACHE_PATH = "sdmc:/3DSBank/titles.txt";

std::string lookupCachedTitle(const std::string& fullTitleId) {
    FILE* f = fopen(TITLE_CACHE_PATH, "r");
    if (!f) return "";
    char line[256];
    std::string result = "";
    while (fgets(line, sizeof(line), f)) {
        std::string str(line);
        size_t eq = str.find('=');
        if (eq == std::string::npos) continue;
        std::string id = toUpperStr(trim(str.substr(0, eq)));
        if (id == fullTitleId) {
            result = trim(str.substr(eq + 1));
            break;
        }
    }
    fclose(f);
    return result;
}

void saveCachedTitle(const std::string& fullTitleId, const std::string& titleName) {
    if (titleName.empty() || titleName == fullTitleId) return;
    if (!lookupCachedTitle(fullTitleId).empty()) return; // 已存在则不重复写入
    ensureDir(BANK_ROOT);
    FILE* f = fopen(TITLE_CACHE_PATH, "a");
    if (!f) return;
    fprintf(f, "%s=%s\n", fullTitleId.c_str(), titleName.c_str());
    fclose(f);
}

// 提取 SMDH 中的可读英文/ASCII标题（优先读英文槽位1，若为空则依次尝试日文0/其他语言槽位）
std::string parseSmdhTitle(const u8* smdhBuf) {
    int langOrder[6] = { 1, 0, 2, 3, 4, 5 };
    for (int idx : langOrder) {
        const u16* utf16Title = (const u16*)(smdhBuf + 0x08 + idx * 0x200);
        std::string asciiName;
        for (int i = 0; i < 64 && utf16Title[i] != 0; ++i) {
            u16 ch = utf16Title[i];
            if (ch >= 32 && ch <= 126) {
                asciiName.push_back((char)ch);
            }
        }
        asciiName = trim(asciiName);
        if (!asciiName.empty()) {
            return asciiName;
        }
    }
    return "";
}

// 读取当前激活槽位的游戏标题，并自动写入本地缓存供其他槽位使用
std::string resolveActiveGameTitle(u64 titleId, const std::string& fullIdStr) {
    u8* smdhBuf = (u8*)malloc(0x36C0);
    if (smdhBuf) {
        u32 bytesRead = 0;
        u32 pathData[4] = { (u32)(titleId & 0xFFFFFFFF), (u32)(titleId >> 32), MEDIATYPE_SD, 0 };
        FS_Path archPath = { PATH_BINARY, 16, pathData };
        u32 filePathData[3] = { 0, 0, 2 }; // icon.bin (SMDH)
        FS_Path filePath = { PATH_BINARY, 12, filePathData };
        Handle fileHandle;
        if (R_SUCCEEDED(FSUSER_OpenFileDirectly(&fileHandle, ARCHIVE_SAVEDATA_AND_CONTENT, archPath, filePath, FS_OPEN_READ, 0))) {
            if (R_SUCCEEDED(FSFILE_Read(fileHandle, &bytesRead, 0, smdhBuf, 0x36C0)) && bytesRead >= 0x2000) {
                FSFILE_Close(fileHandle);
                std::string parsed = parseSmdhTitle(smdhBuf);
                free(smdhBuf);
                if (!parsed.empty()) {
                    saveCachedTitle(fullIdStr, parsed);
                    return parsed;
                }
            } else {
                FSFILE_Close(fileHandle);
            }
        }
        free(smdhBuf);
    }

    std::string cached = lookupCachedTitle(fullIdStr);
    return cached.empty() ? fullIdStr : cached;
}

std::vector<GameItem> scanSlotGames(const std::string& slotName, const std::string& currentSlot) {
    std::vector<GameItem> games;
    std::string slotRoot = getSlotRootPath(slotName, currentSlot);
    if (!dirExists(slotRoot.c_str())) return games;

    std::string idSubpath = findId0Id1Subpath(slotRoot);
    if (idSubpath.empty()) return games;

    std::string baseTitleDir = slotRoot + "/" + idSubpath + "/title";
    std::string appDir    = baseTitleDir + "/00040000";
    std::string updateDir = baseTitleDir + "/0004000e";
    std::string dlcDir    = baseTitleDir + "/0004008c";

    DIR* dir = opendir(appDir.c_str());
    if (!dir) return games;

    struct dirent* ent;
    while ((ent = readdir(dir)) != nullptr) {
        std::string lowId = ent->d_name;
        if (lowId.size() != 8) continue;

        bool validHex = true;
        for (char c : lowId) {
            if (!isxdigit((unsigned char)c)) { validHex = false; break; }
        }
        if (!validHex) continue;

        std::string fullGamePath = appDir + "/" + lowId;
        if (!dirExists(fullGamePath.c_str())) continue;

        std::string upperLow = toUpperStr(lowId);
        std::string fullIdStr = "00040000" + upperLow;
        u64 titleId = strtoull(fullIdStr.c_str(), nullptr, 16);

        GameItem item;
        item.titleIdLow  = lowId;
        item.fullTitleId = fullIdStr;
        item.hasUpdate   = dirExists((updateDir + "/" + lowId).c_str());
        item.hasDlc      = dirExists((dlcDir + "/" + lowId).c_str());

        if (slotName == currentSlot) {
            item.displayName = resolveActiveGameTitle(titleId, fullIdStr);
        } else {
            std::string cached = lookupCachedTitle(fullIdStr);
            item.displayName = cached.empty() ? fullIdStr : cached;
        }
        games.push_back(item);
    }
    closedir(dir);

    std::sort(games.begin(), games.end(), [](const GameItem& a, const GameItem& b) {
        return a.displayName < b.displayName;
    });
    return games;
}

bool moveGameBetweenSlots(const std::string& srcSlot, const std::string& dstSlot,
                          const std::string& currentSlot, const GameItem& game, std::string& errMsg) {
    if (srcSlot == dstSlot) {
        errMsg = "Same slot selected!";
        return false;
    }

    std::string srcRoot = getSlotRootPath(srcSlot, currentSlot);
    std::string dstRoot = getSlotRootPath(dstSlot, currentSlot);

    std::string idSubpath = findId0Id1Subpath(srcRoot);
    if (idSubpath.empty()) {
        errMsg = "Source ID0/ID1 missing!";
        return false;
    }

    std::string dstIdSubpath = findId0Id1Subpath(dstRoot);
    if (dstIdSubpath.empty()) {
        dstIdSubpath = idSubpath;
        size_t slashPos = dstIdSubpath.find('/');
        std::string id0 = dstIdSubpath.substr(0, slashPos);
        ensureDir(dstRoot.c_str());
        ensureDir((dstRoot + "/" + id0).c_str());
        ensureDir((dstRoot + "/" + dstIdSubpath).c_str());
    }

    std::string srcTitleBase = srcRoot + "/" + idSubpath + "/title";
    std::string dstTitleBase = dstRoot + "/" + dstIdSubpath + "/title";
    ensureDir(dstTitleBase.c_str());

    const char* categories[3] = { "00040000", "0004000e", "0004008c" };

    std::string dstMainGame = dstTitleBase + "/00040000/" + game.titleIdLow;
    if (dirExists(dstMainGame.c_str())) {
        errMsg = "Game exists in " + dstSlot + "!";
        return false;
    }

    for (const char* cat : categories) {
        std::string srcCatDir = srcTitleBase + "/" + cat + "/" + game.titleIdLow;
        if (!dirExists(srcCatDir.c_str())) continue;

        std::string dstCatParent = dstTitleBase + "/" + cat;
        ensureDir(dstCatParent.c_str());
        std::string dstCatDir = dstCatParent + "/" + game.titleIdLow;

        if (dirExists(dstCatDir.c_str())) continue;

        if (rename(srcCatDir.c_str(), dstCatDir.c_str()) != 0) {
            errMsg = std::string("Move failed: ") + cat;
            return false;
        }
    }

    return true;
}

///////////////////////////////////////////////////////////////////3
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

void renderMainUI(const std::vector<SlotItem>& slots, int cursor, const std::string& currentSlot, const std::string& statusMsg) {
    u8* fb = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, nullptr, nullptr);
    clearScreen(fb, COL_BG);

    drawBigText(fb, 12, 8, "Fast3DSBank", COL_CYAN);
    drawBigText(fb, 220, 8, "[" + currentSlot + "]", COL_GREEN);
    drawRect(fb, 10, 28, 380, 2, COL_GRAY);

    int maxVisible = 6;
    int startIdx = (cursor >= maxVisible) ? (cursor - maxVisible + 1) : 0;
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

    drawRect(fb, 10, 172, 380, 2, COL_GRAY);
    drawBigText(fb, 12, 178, "[A]Switch [X]Games [Y]New", COL_WHITE);

    if (!statusMsg.empty()) {
        drawBigText(fb, 12, 206, statusMsg, COL_RED);
    } else {
        drawBigText(fb, 12, 206, "[START]Exit", COL_GRAY);
    }

    gfxFlushBuffers();
    gfxSwapBuffers();
}

void renderGamesUI(const std::string& inspectSlot,
                   const std::vector<GameItem>& games,
                   int gameCursor,
                   bool selectingTarget,
                   const std::vector<SlotItem>& targetSlots,
                   int targetCursor,
                   const std::string& statusMsg,
                   bool isSuccessMsg) {
    u8* fb = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, nullptr, nullptr);
    clearScreen(fb, COL_BG);

    std::string header = inspectSlot + " (" + std::to_string(games.size()) + ")";
    drawBigText(fb, 12, 8, header, COL_CYAN);
    drawRect(fb, 10, 28, 380, 2, COL_GRAY);

    if (games.empty()) {
        drawBigText(fb, 24, 90, "No games in this slot.", COL_GRAY);
    } else {
        int maxVisible = 6;
        int startIdx = (gameCursor >= maxVisible) ? (gameCursor - maxVisible + 1) : 0;
        int endIdx = std::min((int)games.size(), startIdx + maxVisible);

        int rowY = 36;
        for (int i = startIdx; i < endIdx; ++i) {
            bool isSelected = (i == gameCursor);
            if (isSelected) {
                drawRect(fb, 10, rowY - 2, 380, 20, COL_SEL_BG);
                drawBigText(fb, 14, rowY, ">", COL_YELLOW);
            }
            Color textCol = isSelected ? COL_YELLOW : COL_WHITE;
            std::string label = games[i].displayName;
            if (label.size() > 18) label = label.substr(0, 17) + "~";
            drawBigText(fb, 34, rowY, label, textCol);

            std::string extra;
            if (games[i].hasUpdate) extra += "+U";
            if (games[i].hasDlc)    extra += "+D";
            if (!extra.empty()) {
                drawBigText(fb, 326, rowY, extra, COL_GREEN);
            }
            rowY += 22;
        }
    }

    if (selectingTarget && !targetSlots.empty()) {
        drawRect(fb, 36, 44, 328, 126, COL_BOX_BG);
        drawRect(fb, 36, 44, 328, 2, COL_YELLOW);
        drawRect(fb, 36, 168, 328, 2, COL_YELLOW);
        drawBigText(fb, 48, 52, "Move game to:", COL_YELLOW);

        int maxPop = 4;
        int pStart = (targetCursor >= maxPop) ? (targetCursor - maxPop + 1) : 0;
        int pEnd = std::min((int)targetSlots.size(), pStart + maxPop);
        int py = 76;
        for (int i = pStart; i < pEnd; ++i) {
            bool sel = (i == targetCursor);
            if (sel) {
                drawRect(fb, 46, py - 2, 308, 20, COL_SEL_BG);
                drawBigText(fb, 50, py, ">", COL_GREEN);
            }
            drawBigText(fb, 72, py, targetSlots[i].folderName, sel ? COL_GREEN : COL_WHITE);
            py += 22;
        }
    }

    drawRect(fb, 10, 172, 380, 2, COL_GRAY);
    if (selectingTarget) {
        drawBigText(fb, 12, 178, "[A]Confirm Move [B]Cancel", COL_YELLOW);
    } else {
        drawBigText(fb, 12, 178, "[A]Move Game [B]Back", COL_WHITE);
    }

    if (!statusMsg.empty()) {
        drawBigText(fb, 12, 206, statusMsg, isSuccessMsg ? COL_GREEN : COL_RED);
    }

    gfxFlushBuffers();
    gfxSwapBuffers();
}
/////////////////////////////////////////////////////////////////////////////4
enum AppScreen {
    SCREEN_SLOTS,
    SCREEN_GAMES
};

int main(int argc, char* argv[]) {
    gfxInitDefault();
    gfxSetDoubleBuffering(GFX_TOP, true);

    Result nsRes = nsInit();

    std::string currentSlot = readCurrentSlot();
    std::vector<SlotItem> slots = getSlots(currentSlot);
    int slotCursor = 0;

    for (size_t i = 0; i < slots.size(); ++i) {
        if (slots[i].folderName == currentSlot) {
            slotCursor = (int)i;
            break;
        }
    }

    AppScreen screen = SCREEN_SLOTS;
    std::string statusMsg = "";
    bool isSuccessMsg = false;

    std::string inspectSlot = "";
    std::vector<GameItem> slotGames;
    int gameCursor = 0;
    bool selectingTarget = false;
    std::vector<SlotItem> targetSlots;
    int targetCursor = 0;

    renderMainUI(slots, slotCursor, currentSlot, statusMsg);

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();

        if (kDown & KEY_START) {
            break;
        }

        if (screen == SCREEN_SLOTS) {
            if (kDown & KEY_UP) {
                slotCursor = (slotCursor - 1 + (int)slots.size()) % (int)slots.size();
                statusMsg.clear();
                renderMainUI(slots, slotCursor, currentSlot, statusMsg);
            } else if (kDown & KEY_DOWN) {
                slotCursor = (slotCursor + 1) % (int)slots.size();
                statusMsg.clear();
                renderMainUI(slots, slotCursor, currentSlot, statusMsg);
            } else if (kDown & KEY_Y) {
                std::string newName = "Slot" + std::to_string(slots.size());
                slots.push_back({newName, false});
                slotCursor = (int)slots.size() - 1;
                statusMsg = "Added " + newName;
                renderMainUI(slots, slotCursor, currentSlot, statusMsg);
            } else if (kDown & KEY_X) {
                inspectSlot = slots[slotCursor].folderName;
                slotGames = scanSlotGames(inspectSlot, currentSlot);
                gameCursor = 0;
                selectingTarget = false;
                statusMsg.clear();
                isSuccessMsg = false;
                screen = SCREEN_GAMES;
                renderGamesUI(inspectSlot, slotGames, gameCursor, selectingTarget, targetSlots, targetCursor, statusMsg, isSuccessMsg);
            } else if (kDown & KEY_A) {
                std::string target = slots[slotCursor].folderName;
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
                    renderMainUI(slots, slotCursor, currentSlot, statusMsg);
                }
            }
        } else if (screen == SCREEN_GAMES) {
            if (!selectingTarget) {
                if (kDown & KEY_B) {
                    slots = getSlots(currentSlot);
                    statusMsg.clear();
                    screen = SCREEN_SLOTS;
                    renderMainUI(slots, slotCursor, currentSlot, statusMsg);
                } else if ((kDown & KEY_UP) && !slotGames.empty()) {
                    gameCursor = (gameCursor - 1 + (int)slotGames.size()) % (int)slotGames.size();
                    statusMsg.clear();
                    renderGamesUI(inspectSlot, slotGames, gameCursor, selectingTarget, targetSlots, targetCursor, statusMsg, isSuccessMsg);
                } else if ((kDown & KEY_DOWN) && !slotGames.empty()) {
                    gameCursor = (gameCursor + 1) % (int)slotGames.size();
                    statusMsg.clear();
                    renderGamesUI(inspectSlot, slotGames, gameCursor, selectingTarget, targetSlots, targetCursor, statusMsg, isSuccessMsg);
                } else if ((kDown & KEY_A) && !slotGames.empty()) {
                    targetSlots.clear();
                    for (const auto& s : slots) {
                        if (s.folderName != inspectSlot) {
                            targetSlots.push_back(s);
                        }
                    }
                    if (!targetSlots.empty()) {
                        selectingTarget = true;
                        targetCursor = 0;
                        statusMsg.clear();
                        renderGamesUI(inspectSlot, slotGames, gameCursor, selectingTarget, targetSlots, targetCursor, statusMsg, isSuccessMsg);
                    }
                }
            } else {
                if (kDown & KEY_B) {
                    selectingTarget = false;
                    statusMsg.clear();
                    renderGamesUI(inspectSlot, slotGames, gameCursor, selectingTarget, targetSlots, targetCursor, statusMsg, isSuccessMsg);
                } else if (kDown & KEY_UP) {
                    targetCursor = (targetCursor - 1 + (int)targetSlots.size()) % (int)targetSlots.size();
                    renderGamesUI(inspectSlot, slotGames, gameCursor, selectingTarget, targetSlots, targetCursor, statusMsg, isSuccessMsg);
                } else if (kDown & KEY_DOWN) {
                    targetCursor = (targetCursor + 1) % (int)targetSlots.size();
                    renderGamesUI(inspectSlot, slotGames, gameCursor, selectingTarget, targetSlots, targetCursor, statusMsg, isSuccessMsg);
                } else if (kDown & KEY_A) {
                    std::string dstSlot = targetSlots[targetCursor].folderName;
                    std::string err;
                    if (moveGameBetweenSlots(inspectSlot, dstSlot, currentSlot, slotGames[gameCursor], err)) {
                        statusMsg = "Moved to " + dstSlot + "!";
                        isSuccessMsg = true;
                        slotGames = scanSlotGames(inspectSlot, currentSlot);
                        if (gameCursor >= (int)slotGames.size() && gameCursor > 0) {
                            gameCursor = (int)slotGames.size() - 1;
                        }
                    } else {
                        statusMsg = err;
                        isSuccessMsg = false;
                    }
                    selectingTarget = false;
                    renderGamesUI(inspectSlot, slotGames, gameCursor, selectingTarget, targetSlots, targetCursor, statusMsg, isSuccessMsg);
                }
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
