#include <3ds.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <sys/stat.h>
#include <dirent.h>
#include <unordered_set>

static const char* N3DS_DIR         = "sdmc:/Nintendo 3DS";
static const char* BANK_ROOT        = "sdmc:/3DSBank";
static const char* INI_PATH         = "sdmc:/3DSBank/3DSBank.ini";
static const char* TITLE_CACHE_PATH = "sdmc:/3DSBank/titles.txt";
static const char* ICON_PACK_PATH   = "sdmc:/3DSBank/icons.dat";


extern const u8 default_font_bin[];

static const int SCREEN_W = 400;
static const int SCREEN_H = 240;

struct Color { u8 r, g, b; };

static const Color COL_BG      = { 18,  22,  30};
static const Color COL_WHITE   = {240, 240, 240};
static const Color COL_CYAN    = { 80, 220, 255};
static const Color COL_GREEN   = { 80, 240, 120};
static const Color COL_YELLOW  = {255, 220,  60};
static const Color COL_GRAY    = {140, 150, 165};
static const Color COL_RED     = {255,  90,  90};
static const Color COL_SEL_BG  = { 40,  55,  80};
static const Color COL_BOX_BG  = { 28,  36,  52};

static bool g_hasSysFont = false;

struct SlotItem {
    std::string folderName;
    bool exists;
};

struct GameItem {
    std::string titleIdLow;
    std::string fullTitleId;
    u64 titleId;
    std::string displayName;
    bool hasUpdate;
    bool hasDlc;
    bool smdhLoaded;
    bool hasIcon;
    u16 smallIcon[24 * 24];
};

void clearScreen(u8* fb, Color c) {
    if (!fb) return;
    for (int i = 0; i < SCREEN_W * SCREEN_H; ++i) {
        fb[i * 3 + 0] = c.b;
        fb[i * 3 + 1] = c.g;
        fb[i * 3 + 2] = c.r;
    }
}

void drawRect(u8* fb, int x, int y, int w, int h, Color c) {
    if (!fb) return;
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

inline void blendPixel(u8* fb, int px, int py, Color c, u8 alpha) {
    if (!fb || alpha == 0 || px < 0 || px >= SCREEN_W || py < 0 || py >= SCREEN_H) return;
    int idx = (px * SCREEN_H + (SCREEN_H - 1 - py)) * 3;
    if (alpha == 255) {
        fb[idx + 0] = c.b;
        fb[idx + 1] = c.g;
        fb[idx + 2] = c.r;
    } else {
        u32 a = alpha;
        u32 inv = 255 - a;
        fb[idx + 0] = (u8)((c.b * a + fb[idx + 0] * inv) / 255);
        fb[idx + 1] = (u8)((c.g * a + fb[idx + 1] * inv) / 255);
        fb[idx + 2] = (u8)((c.r * a + fb[idx + 2] * inv) / 255);
    }
}
//////////2
void drawSysGlyph(u8* fb, int dstX, int dstY, const fontGlyphPos_s& gpos, Color c, float scale) {
    const u8* sheet = (const u8*)fontGetGlyphSheetTex(NULL, gpos.sheetIndex);
    if (!sheet) return;

    TGLP_s* tglp = fontGetGlyphInfo(NULL);
    int sheetW = tglp->sheetWidth;
    int sheetH = tglp->sheetHeight;
    if (sheetW <= 0 || sheetH <= 0) return;

    int srcX0 = (int)(gpos.texcoord.left   * sheetW + 0.5f);
    int srcX1 = (int)(gpos.texcoord.right  * sheetW + 0.5f);
    int srcY0 = (int)((1.0f - gpos.texcoord.top)    * sheetH + 0.5f);
    int srcY1 = (int)((1.0f - gpos.texcoord.bottom) * sheetH + 0.5f);

    if (srcX0 > srcX1) std::swap(srcX0, srcX1);
    if (srcY0 > srcY1) std::swap(srcY0, srcY1);

    int gw = srcX1 - srcX0;
    int gh = srcY1 - srcY0;
    if (gw <= 0 || gh <= 0) return;

    int drawW = std::max(1, (int)(gw * scale + 0.5f));
    int drawH = std::max(1, (int)(gh * scale + 0.5f));

    static const u8 tileOrder[64] = {
         0,  1,  4,  5, 16, 17, 20, 21,
         2,  3,  6,  7, 18, 19, 22, 23,
         8,  9, 12, 13, 24, 25, 28, 29,
        10, 11, 14, 15, 26, 27, 30, 31,
        32, 33, 36, 37, 48, 49, 52, 53,
        34, 35, 38, 39, 50, 51, 54, 55,
        40, 41, 44, 45, 56, 57, 60, 61,
        42, 43, 46, 47, 58, 59, 62, 63
    };

    int tilesPerRow = sheetW / 8;

    for (int dy = 0; dy < drawH; ++dy) {
        int sy = srcY0 + (dy * gh) / drawH;
        if (sy < 0 || sy >= sheetH) continue;
        int ty = sy / 8;
        int py = sy % 8;

        for (int dx = 0; dx < drawW; ++dx) {
            int sx = srcX0 + (dx * gw) / drawW;
            if (sx < 0 || sx >= sheetW) continue;
            int tx = sx / 8;
            int px = sx % 8;

            int tileIdx = ty * tilesPerRow + tx;
            int inTile = tileOrder[py * 8 + px];

            u8 byteVal = sheet[tileIdx * 32 + (inTile >> 1)];
            u8 a4 = (inTile & 1) ? (byteVal >> 4) : (byteVal & 0x0F);
            if (a4 > 0) {
                blendPixel(fb, dstX + dx, dstY + dy, c, a4 * 17);
            }
        }
    }
}

void drawAsciiFallbackChar(u8* fb, int x, int y, char ch, Color c) {
    unsigned char uch = (unsigned char)ch;
    if (uch < 32 || uch > 126) uch = '?';
    const u8* glyph = default_font_bin + uch * 8;
    for (int row = 0; row < 8; ++row) {
        u8 bits = glyph[row];
        int dy0 = (row * 3) / 2;
        int dy1 = ((row + 1) * 3) / 2;
        int h = dy1 - dy0;
        for (int col = 0; col < 8; ++col) {
            if (bits & (1 << (7 - col))) {
                int dx0 = (col * 3) / 2;
                int dx1 = ((col + 1) * 3) / 2;
                drawRect(fb, x + dx0, y + dy0, dx1 - dx0, h, c);
            }
        }
    }
}

void drawMedText(u8* fb, int x, int y, const std::string& text, Color c, int maxX = SCREEN_W - 10) {
    if (!g_hasSysFont) {
        int curX = x;
        for (char ch : text) {
            if (curX + 12 > maxX) break;
            drawAsciiFallbackChar(fb, curX, y, ch, c);
            curX += 12;
        }
        return;
    }

    const float scale = 0.76f;
    TGLP_s* tglp = fontGetGlyphInfo(NULL);
    int baselineOffset = (int)(tglp->baselinePos * scale);

    const uint8_t* p = (const uint8_t*)text.c_str();
    float curX = (float)x;

    while (*p) {
        uint32_t codepoint = 0;
        ssize_t units = decode_utf8(&codepoint, p);
        if (units <= 0) {
            p++;
            continue;
        }
        p += units;

        if (codepoint == '\r' || codepoint == '\n') continue;

        int glyphIdx = fontGlyphIndexFromCodePoint(NULL, codepoint);
        fontGlyphPos_s gpos;
        fontCalcGlyphPos(&gpos, NULL, glyphIdx, GLYPH_POS_CALC_VTXCOORD, scale, scale);

        float adv = gpos.xAdvance;
        if (adv <= 0.1f) adv = 12.0f * scale;
        if (curX + adv > maxX) break;

        int drawX = (int)(curX + gpos.vtxcoord.left + 0.5f);
        int drawY = y + baselineOffset + (int)(gpos.vtxcoord.top + 0.5f) - 17;
        drawSysGlyph(fb, drawX, drawY, gpos, c, scale);

        curX += adv;
    }
}

void drawSmallIcon(u8* fb, int dstX, int dstY, const u16* iconData, bool hasIcon) {
    const int iconSize = 24;
    if (!hasIcon || !iconData) {
        drawRect(fb, dstX, dstY, iconSize, iconSize, {55, 65, 85});
        drawRect(fb, dstX + 2, dstY + 2, iconSize - 4, iconSize - 4, {35, 42, 56});
        return;
    }

    static const u8 tileOrder[64] = {
         0,  1,  4,  5, 16, 17, 20, 21,
         2,  3,  6,  7, 18, 19, 22, 23,
         8,  9, 12, 13, 24, 25, 28, 29,
        10, 11, 14, 15, 26, 27, 30, 31,
        32, 33, 36, 37, 48, 49, 52, 53,
        34, 35, 38, 39, 50, 51, 54, 55,
        40, 41, 44, 45, 56, 57, 60, 61,
        42, 43, 46, 47, 58, 59, 62, 63
    };

    for (int sy = 0; sy < iconSize; ++sy) {
        int py = dstY + sy;
        if (py < 0 || py >= SCREEN_H) continue;
        int ty = sy / 8;
        int inY = sy % 8;

        for (int sx = 0; sx < iconSize; ++sx) {
            int px = dstX + sx;
            if (px < 0 || px >= SCREEN_W) continue;
            int tx = sx / 8;
            int inX = sx % 8;

            int tileIdx = ty * 3 + tx;
            int inTile = tileOrder[inY * 8 + inX];
            u16 rgb565 = iconData[tileIdx * 64 + inTile];

            u8 r = (u8)(((rgb565 >> 11) & 0x1F) * 255 / 31);
            u8 g = (u8)(((rgb565 >> 5)  & 0x3F) * 255 / 63);
            u8 b = (u8)(( rgb565        & 0x1F) * 255 / 31);

            int idx = (px * SCREEN_H + (SCREEN_H - 1 - py)) * 3;
            fb[idx + 0] = b;
            fb[idx + 1] = g;
            fb[idx + 2] = r;
        }
    }
}
//////////////3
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

std::string decodeUtf16LeToUtf8(const u8* rawBytes, size_t maxChars) {
    std::string out;
    out.reserve(maxChars * 3);

    for (size_t i = 0; i < maxChars; ++i) {
        u16 ch = (u16)(rawBytes[i * 2] | (rawBytes[i * 2 + 1] << 8));
        if (ch == 0x0000) break;

        if (ch == '\n' || ch == '\r' || ch == '\t') {
            out.push_back(' ');
            continue;
        }

        u32 cp = ch;
        if (ch >= 0xD800 && ch <= 0xDBFF && (i + 1) < maxChars) {
            u16 low = (u16)(rawBytes[(i + 1) * 2] | (rawBytes[(i + 1) * 2 + 1] << 8));
            if (low >= 0xDC00 && low <= 0xDFFF) {
                cp = 0x10000 + (((u32)(ch - 0xD800) << 10) | (u32)(low - 0xDC00));
                i++;
            } else {
                continue;
            }
        } else if (ch >= 0xDC00 && ch <= 0xDFFF) {
            continue;
        }

        if (cp < 0x80) {
            out.push_back((char)cp);
        } else if (cp < 0x800) {
            out.push_back((char)(0xC0 | (cp >> 6)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back((char)(0xE0 | (cp >> 12)));
            out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        } else {
            out.push_back((char)(0xF0 | (cp >> 18)));
            out.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        }
    }

    size_t first = out.find_first_not_of(' ');
    if (first == std::string::npos) return "";
    size_t last = out.find_last_not_of(' ');
    return out.substr(first, last - first + 1);
}

// 单文件图标打包格式：每条记录固定 16 字节 TitleID + 1152 字节 RGB565 图标 = 1168 字节
#pragma pack(push, 1)
struct IconCacheRecord {
    char titleId[16];
    u16 pixels[24 * 24];
};
#pragma pack(pop)

std::unordered_map<std::string, std::string> loadTitleCacheMap() {
    std::unordered_map<std::string, std::string> map;
    const char* paths[2] = { TITLE_CACHE_PATH, "sdmc:/3ds/titles.txt" };
    for (const char* p : paths) {
        FILE* f = fopen(p, "r");
        if (!f) continue;
        char line[256];
        while (fgets(line, sizeof(line), f)) {
            std::string s(line);
            size_t eq = s.find('=');
            if (eq == std::string::npos) continue;
            std::string k = toUpperStr(trim(s.substr(0, eq)));
            std::string v = trim(s.substr(eq + 1));
            if (k.size() == 16 && !v.empty() && !map.count(k)) {
                map[k] = v;
            }
        }
        fclose(f);
    }
    return map;
}

// 一次性顺序读取整个 icons.dat 到内存（耗时 < 10ms）
std::unordered_map<std::string, std::vector<u16>> loadAllCachedIcons() {
    std::unordered_map<std::string, std::vector<u16>> iconMap;
    FILE* f = fopen(ICON_PACK_PATH, "rb");
    if (!f) return iconMap;
    IconCacheRecord rec;
    while (fread(&rec, sizeof(IconCacheRecord), 1, f) == 1) {
        std::string id(rec.titleId, 16);
        iconMap[id] = std::vector<u16>(rec.pixels, rec.pixels + 24 * 24);
    }
    fclose(f);
    return iconMap;
}

void appendTitleCache(const std::string& fullTitleId, const std::string& titleName) {
    if (titleName.empty() || titleName == fullTitleId) return;
    ensureDir(BANK_ROOT);
    FILE* f = fopen(TITLE_CACHE_PATH, "a");
    if (!f) return;
    fprintf(f, "%s=%s\n", fullTitleId.c_str(), titleName.c_str());
    fclose(f);
}

void appendIconCache(const std::string& fullTitleId, const u16* iconData) {
    if (fullTitleId.size() != 16 || !iconData) return;
    ensureDir(BANK_ROOT);
    FILE* f = fopen(ICON_PACK_PATH, "ab");
    if (!f) return;
    IconCacheRecord rec;
    memcpy(rec.titleId, fullTitleId.c_str(), 16);
    memcpy(rec.pixels, iconData, 24 * 24 * sizeof(u16));
    fwrite(&rec, sizeof(IconCacheRecord), 1, f);
    fclose(f);
}

bool loadGameSMDHInfo(u64 titleId, u16* outIcon, std::string& outName) {
    u32 archParams[4] = {
        (u32)(titleId & 0xFFFFFFFF),
        (u32)(titleId >> 32),
        MEDIATYPE_SD,
        0
    };
    u32 iconLowPath[5] = { 0, 0, 2, 0x6E6F6369, 0 };
    FS_Path aPath = { PATH_BINARY, sizeof(archParams), archParams };
    FS_Path fPath = { PATH_BINARY, sizeof(iconLowPath), iconLowPath };

    Handle fh = 0;
    Result res = FSUSER_OpenFileDirectly(&fh, ARCHIVE_SAVEDATA_AND_CONTENT, aPath, fPath, FS_OPEN_READ, 0);
    if (R_FAILED(res)) return false;

    static u8 smdhBuf[0x36C0];
    u32 bytesRead = 0;
    res = FSFILE_Read(fh, &bytesRead, 0, smdhBuf, 0x36C0);
    FSFILE_Close(fh);

    if (R_FAILED(res) || bytesRead != 0x36C0 || memcmp(smdhBuf, "SMDH", 4) != 0) {
        return false;
    }

    memcpy(outIcon, smdhBuf + 0x2040, 0x480);

    static const int langPriority[16] = { 6, 11, 1, 0, 2, 3, 4, 5, 7, 8, 9, 10, 12, 13, 14, 15 };

    for (int lang : langPriority) {
        const u8* titleSlot = smdhBuf + 0x08 + lang * 0x200;
        std::string title = decodeUtf16LeToUtf8(titleSlot, 0x40);
        if (!title.empty()) {
            outName = title;
            break;
        }
    }

    if (outName.empty()) {
        for (int lang : langPriority) {
            const u8* longTitleSlot = smdhBuf + 0x08 + lang * 0x200 + 0x80;
            std::string title = decodeUtf16LeToUtf8(longTitleSlot, 0x80);
            if (!title.empty()) {
                outName = title;
                break;
            }
        }
    }

    return true;
}



////////////////4
std::string getSlotRootPath(const std::string& slotName, const std::string& currentSlot) {
    if (slotName == currentSlot) {
        return N3DS_DIR;
    }
    return std::string(BANK_ROOT) + "/" + slotName;
}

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

// 辅助函数：一次性读取目录下的所有8位十六进制子文件夹名，避免反复 stat()
std::unordered_set<std::string> listHex8Subdirs(const std::string& parentDir) {
    std::unordered_set<std::string> set;
    DIR* d = opendir(parentDir.c_str());
    if (!d) return set;
    struct dirent* ent;
    while ((ent = readdir(d)) != nullptr) {
        std::string name = ent->d_name;
        if (name.size() == 8) {
            set.insert(name);
        }
    }
    closedir(d);
    return set;
}

std::vector<GameItem> scanSlotGames(const std::string& slotName, const std::string& currentSlot) {
    std::vector<GameItem> games;
    std::string slotRoot = getSlotRootPath(slotName, currentSlot);
    std::string idSubpath = findId0Id1Subpath(slotRoot);
    if (idSubpath.empty()) return games;

    std::string baseTitleDir = slotRoot + "/" + idSubpath + "/title";
    std::string appDir    = baseTitleDir + "/00040000";
    std::string updateDir = baseTitleDir + "/0004000e";
    std::string dlcDir    = baseTitleDir + "/0004008c";

    auto appIds    = listHex8Subdirs(appDir);
    if (appIds.empty()) return games;
    auto updateIds = listHex8Subdirs(updateDir);
    auto dlcIds    = listHex8Subdirs(dlcDir);

    auto cacheMap = loadTitleCacheMap();
    auto iconMap  = loadAllCachedIcons();
    bool isActiveSlot = (slotName == currentSlot);

    int total = (int)appIds.size();
    int idx = 0;

    for (const std::string& lowId : appIds) {
        idx++;
        bool validHex = true;
        for (char c : lowId) {
            if (!isxdigit((unsigned char)c)) { validHex = false; break; }
        }
        if (!validHex) continue;

        std::string upperLow = toUpperStr(lowId);
        std::string fullIdStr = "00040000" + upperLow;
        u64 titleId = strtoull(fullIdStr.c_str(), nullptr, 16);

        GameItem item;
        item.titleIdLow  = lowId;
        item.fullTitleId = fullIdStr;
        item.titleId     = titleId;
        item.hasUpdate   = (updateIds.count(lowId) > 0);
        item.hasDlc      = (dlcIds.count(lowId) > 0);
        item.smdhLoaded  = true;
        item.hasIcon     = false;
        memset(item.smallIcon, 0, sizeof(item.smallIcon));

        bool hasCachedName = (cacheMap.count(fullIdStr) > 0);
        bool hasCachedIcon = (iconMap.count(fullIdStr) > 0);

        if (hasCachedName) {
            item.displayName = cacheMap[fullIdStr];
        } else {
            item.displayName = fullIdStr;
        }

        if (hasCachedIcon) {
            memcpy(item.smallIcon, iconMap[fullIdStr].data(), 24 * 24 * sizeof(u16));
            item.hasIcon = true;
        }

        // 仅当在活动槽位且缓存缺失时，才调用系统接口解密读取 SMDH 并增量写入缓存
        if (isActiveSlot && (!hasCachedName || !hasCachedIcon)) {
            u8* fb = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, nullptr, nullptr);
            if (fb) {
                clearScreen(fb, COL_BG);
                char msg[64];
                snprintf(msg, sizeof(msg), "Caching %s (%d/%d)...", slotName.c_str(), idx, total);
                drawMedText(fb, 24, 100, msg, COL_YELLOW);
                gfxFlushBuffers();
                gfxSwapBuffers();
            }

            std::string smdhName;
            u16 tmpIcon[24 * 24];
            if (loadGameSMDHInfo(titleId, tmpIcon, smdhName)) {
                if (!hasCachedIcon) {
                    memcpy(item.smallIcon, tmpIcon, 24 * 24 * sizeof(u16));
                    item.hasIcon = true;
                    appendIconCache(fullIdStr, tmpIcon);
                    iconMap[fullIdStr] = std::vector<u16>(tmpIcon, tmpIcon + 24 * 24);
                }
                if (!hasCachedName && !smdhName.empty()) {
                    item.displayName = smdhName;
                    appendTitleCache(fullIdStr, smdhName);
                    cacheMap[fullIdStr] = smdhName;
                }
            }
        }

        games.push_back(item);
    }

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
    // 清理源槽位与目标槽位的 Home Menu 桌面图标缓存，强制系统下次进入时刷新桌面
    const char* homeMenuExtIds[3] = { "00000082", "0000008f", "00000098" };
    std::string extDirs[2] = {
        srcRoot + "/" + idSubpath + "/extdata/00000000",
        dstRoot + "/" + dstIdSubpath + "/extdata/00000000"
    };
    for (const auto& baseExt : extDirs) {
        for (const char* extId : homeMenuExtIds) {
            std::string cachePath = baseExt + "/" + extId;
            if (dirExists(cachePath.c_str())) {
                // 重命名或删除缓存目录中的 SaveData.dat 触发桌面重建
                std::string saveDat = cachePath + "/00000000/00000001";
                remove(saveDat.c_str());
            }
        }
    }

    return true;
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
/////////////////5
void renderMainUI(const std::vector<SlotItem>& slots, int cursor, const std::string& currentSlot, const std::string& statusMsg) {
    u8* fb = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, nullptr, nullptr);
    clearScreen(fb, COL_BG);

    drawMedText(fb, 10, 4, "Fast3DSBank  [" + currentSlot + "]", COL_CYAN);
    drawRect(fb, 8, 23, 384, 1, COL_GRAY);

    int maxVisible = 6;
    int startIdx = (cursor >= maxVisible) ? (cursor - maxVisible + 1) : 0;
    int endIdx = std::min((int)slots.size(), startIdx + maxVisible);

    int rowY = 30;
    for (int i = startIdx; i < endIdx; ++i) {
        bool isSelected = (i == cursor);
        bool isCurrent  = (slots[i].folderName == currentSlot);

        if (isSelected) {
            drawRect(fb, 8, rowY - 1, 384, 24, COL_SEL_BG);
            drawMedText(fb, 12, rowY + 4, ">", COL_YELLOW);
        }

        Color nameCol = isSelected ? COL_YELLOW : COL_WHITE;
        drawMedText(fb, 30, rowY + 4, slots[i].folderName, nameCol);

        if (isCurrent) {
            drawMedText(fb, 260, rowY + 4, "[ACTIVE]", COL_GREEN);
        } else if (slots[i].exists) {
            drawMedText(fb, 260, rowY + 4, "[READY]", COL_CYAN);
        } else {
            drawMedText(fb, 260, rowY + 4, "[NEW]", COL_GRAY);
        }
        rowY += 27;
    }

    drawRect(fb, 8, 195, 384, 1, COL_GRAY);
    if (!statusMsg.empty()) {
        drawMedText(fb, 10, 201, statusMsg, COL_RED);
    }
    drawMedText(fb, 10, 221, "[A]Switch [X]Games [Y]New [START]Exit", COL_WHITE);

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

    char headerBuf[64];
    snprintf(headerBuf, sizeof(headerBuf), "%s (%d/%d)", inspectSlot.c_str(), games.empty() ? 0 : gameCursor + 1, (int)games.size());
    drawMedText(fb, 10, 4, headerBuf, COL_CYAN);
    drawRect(fb, 8, 23, 384, 1, COL_GRAY);

    if (games.empty()) {
        drawMedText(fb, 20, 95, "No games in this slot.", COL_GRAY);
    } else {
        int maxVisible = 6;
        int startIdx = (gameCursor >= maxVisible) ? (gameCursor - maxVisible + 1) : 0;
        int endIdx = std::min((int)games.size(), startIdx + maxVisible);

        int rowY = 30;
        for (int i = startIdx; i < endIdx; ++i) {
            bool isSelected = (i == gameCursor);
            if (isSelected) {
                drawRect(fb, 8, rowY - 1, 384, 26, COL_SEL_BG);
                drawMedText(fb, 10, rowY + 6, ">", COL_YELLOW);
            }

            drawSmallIcon(fb, 24, rowY, games[i].smallIcon, games[i].hasIcon);

            std::string extra;
            if (games[i].hasUpdate) extra += "+U";
            if (games[i].hasDlc)    extra += "+D";

            int nameMaxX = extra.empty() ? 388 : 342;
            drawMedText(fb, 54, rowY + 6, games[i].displayName, isSelected ? COL_YELLOW : COL_WHITE, nameMaxX);

            if (!extra.empty()) {
                drawMedText(fb, 346, rowY + 6, extra, COL_GREEN, 390);
            }
            rowY += 27;
        }
    }

    if (selectingTarget && !targetSlots.empty()) {
        drawRect(fb, 40, 42, 320, 142, COL_BOX_BG);
        drawRect(fb, 40, 42, 320, 2, COL_YELLOW);
        drawRect(fb, 40, 182, 320, 2, COL_YELLOW);
        drawMedText(fb, 52, 48, "Move game to:", COL_YELLOW);

        int maxPop = 4;
        int pStart = (targetCursor >= maxPop) ? (targetCursor - maxPop + 1) : 0;
        int pEnd = std::min((int)targetSlots.size(), pStart + maxPop);
        int py = 74;
        for (int i = pStart; i < pEnd; ++i) {
            bool sel = (i == targetCursor);
            if (sel) {
                drawRect(fb, 50, py - 2, 300, 22, COL_SEL_BG);
                drawMedText(fb, 54, py + 2, ">", COL_GREEN);
            }
            drawMedText(fb, 72, py + 2, targetSlots[i].folderName, sel ? COL_GREEN : COL_WHITE);
            py += 25;
        }
    }

    drawRect(fb, 8, 195, 384, 1, COL_GRAY);
    if (!games.empty()) {
        drawMedText(fb, 10, 201, "ID:" + games[gameCursor].fullTitleId, COL_GRAY);
    }

    if (!statusMsg.empty()) {
        drawMedText(fb, 10, 221, statusMsg, isSuccessMsg ? COL_GREEN : COL_RED);
    } else if (selectingTarget) {
        drawMedText(fb, 10, 221, "[A]Confirm Move   [B]Cancel", COL_YELLOW);
    } else {
        drawMedText(fb, 10, 221, "[A]Move Game [L/R]Pg [B]Back", COL_WHITE);
    }

    gfxFlushBuffers();
    gfxSwapBuffers();
}

enum AppScreen {
    SCREEN_SLOTS,
    SCREEN_GAMES
};

int main(int argc, char* argv[]) {
    gfxInitDefault();
    gfxSetDoubleBuffering(GFX_TOP, true);

    g_hasSysFont = R_SUCCEEDED(fontEnsureMapped());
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
                    drawMedText(fb, 24, 90, "Switched to " + target + "!", COL_GREEN);
                    drawMedText(fb, 24, 120, "Rebooting 3DS...", COL_WHITE);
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
                } else if ((kDown & KEY_L) && !slotGames.empty()) {
                    gameCursor = std::max(0, gameCursor - 6);
                    statusMsg.clear();
                    renderGamesUI(inspectSlot, slotGames, gameCursor, selectingTarget, targetSlots, targetCursor, statusMsg, isSuccessMsg);
                } else if ((kDown & KEY_R) && !slotGames.empty()) {
                    gameCursor = std::min((int)slotGames.size() - 1, gameCursor + 6);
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
