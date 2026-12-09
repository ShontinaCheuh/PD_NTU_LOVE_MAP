#include <iostream>
#include <fstream>   // moveToProgramFolder()：檢查資料檔在不在
#include <stdexcept>
#include <cstdlib>   // system()
#include <cstring>   // strlen()
#include <cstdio>    // sscanf()：拆解滑鼠點擊的控制碼
#include "ConsoleUI.h"
#include "DataLoader.h"
#include "Config.h"
#ifdef _WIN32
#include <windows.h>      // Windows：設定終端機編碼、顏色、取得視窗大小、等待輸入
#include <direct.h>       // Windows：_chdir()，切換目前的資料夾
#else
#include <sys/ioctl.h>    // Mac / Linux：取得終端機視窗大小
#include <sys/select.h>   // Mac / Linux：等待輸入時可以設定時間上限
#include <unistd.h>
#include <termios.h>      // Mac / Linux：讀地圖點擊時，暫時改成「按一個鍵就讀一個鍵」
#include <ctime>          // Mac / Linux：nanosleep()，播放動畫時暫停一下
#include <csignal>        // Mac / Linux：按 Ctrl+C 中止時，先把終端機設定恢復原狀
#endif
using namespace std;

// =====================================================================
// 外觀設定：想調整畫面只要改這裡
// =====================================================================

// 配色主題：1 = 星夜（深靛藍＋香檳金）、2 = 粉霧（淺粉＋玫瑰＋半透明星夜藍，預設）
const int THEME = 2;

// 是否使用 24 位元真彩色。若某台電腦顏色怪怪的（例如底色變成亮藍色），
// 改成 false 會改用 256 色（顏色比較不細緻，但所有終端機都支援）
const bool USE_TRUE_COLOR = true;

// 是否使用顏色與底色（若終端機出現 ←[38;2 之類的怪字，改成 false 即可）
const bool USE_COLOR = true;

// 畫面內容的寬度：跟著終端機視窗寬度走（左右各留 MARGIN 的空白），
// 視窗拉寬，文字和框框就跟著變寬，畫面比較不會拉得很長。
// 視窗非常寬時最多 MAX_SCREEN_WIDTH 格，太長的一行不好閱讀（想更寬可以調大）
const int MAX_SCREEN_WIDTH = 160;
const string MARGIN = "  ";

// 畫面寬度至少要有幾格，主界面才分成左右兩欄（不夠寬就維持一欄，避免擠在一起）
const int TWO_COLUMN_MIN_WIDTH = 100;

// 好感度進度條總共幾格
const int BAR_LENGTH = 20;

// 按 Enter 後是否清空畫面（除錯時想保留之前的畫面，可以改成 false）
const bool CLEAR_ON_ENTER = true;

// 一個顏色：真彩色用 r、g、b（0~255），256 色模式用 code（256 色表的色號）
struct Color
{
    int r;
    int g;
    int b;
    int code;
};

// 一套配色
struct ColorTheme
{
    Color background;   // 整個畫面的底色
    Color text;         // 一般文字
    Color accent;       // 主色：標題、星星裝飾
    Color second;       // 輔助色：小節標題、愛心
    Color highlight;    // 提示色：選項號碼、可前往的事件
    Color ornament;     // 裝飾色：星星、輸入提示、「按 Enter 繼續 ▼」
    Color muted;        // 淡色：框線、未開放、說明文字
    Color line;         // 分隔線、空的愛心
};

// 星夜：參考《戀與深空》《未定事件簿》的深色夜空＋香檳金
const ColorTheme STARRY_NIGHT =
{
    { 30,  32,  51, 235},   // 底色   深靛藍
    {232, 228, 240, 254},   // 文字   淡薰衣草白
    {217, 185, 122, 180},   // 主色   香檳金
    {215, 166, 195, 182},   // 輔助   霧玫瑰
    {240, 212, 155, 222},   // 提示   淺金
    {217, 185, 122, 180},   // 裝飾   香檳金
    {138, 139, 168, 103},   // 淡色   灰紫
    { 74,  77, 110,  60}    // 線條   深灰藍
};

// 粉霧：參考《戀與製作人》的柔粉＋淡紫，小裝飾用半透明的星夜靛藍（不用黃色）
const ColorTheme PINK_MIST =
{
    {247, 238, 242, 255},   // 底色   淡粉白
    { 74,  59,  79, 238},   // 文字   深紫灰
    {185, 101, 138, 132},   // 主色   玫瑰
    {140, 122, 174, 103},   // 輔助   薰衣草
    {110, 116, 153,  60},   // 提示   星夜藍（選項號碼要清楚，所以深一點）
    {154, 156, 192, 146},   // 裝飾   半透明星夜藍
    {156, 143, 163, 246},   // 淡色   灰粉
    {220, 199, 211, 188}    // 線條   淡粉灰
};

// =====================================================================
// 內部使用的小工具（只在這個檔案中使用）
// =====================================================================

// 這台電腦的終端機是否能顯示顏色（Windows 開啟失敗時會改成 false）
static bool colorEnabled = USE_COLOR;

static const ColorTheme& theme()
{
    if(THEME == 2)
        return PINK_MIST;
    return STARRY_NIGHT;
}

// 顏色控制碼：layer 是 38（文字顏色）或 48（背景色）
static string colorCode(int layer, const Color& c)
{
    if(USE_TRUE_COLOR)
        return "\033[" + to_string(layer) + ";2;" + to_string(c.r) + ";"
               + to_string(c.g) + ";" + to_string(c.b) + "m";
    return "\033[" + to_string(layer) + ";5;" + to_string(c.code) + "m";
}

// 回到「底色＋一般文字」的基本樣式
static string baseStyle()
{
    if(!colorEnabled)
        return "";
    return "\033[0m" + colorCode(48, theme().background) + colorCode(38, theme().text);
}

// 把文字塗上某個顏色，結束後回到基本樣式；bold 表示是否粗體
static string paint(const string& text, const Color& color, bool bold)
{
    if(!colorEnabled)
        return text;
    string style = colorCode(38, color);
    if(bold)
        style = "\033[1m" + style;
    return style + text + baseStyle();
}

// 把同一個符號重複 count 次（符號可能是中文字元，所以用 string 而不是 char）
static string repeatSymbol(const string& symbol, int count)
{
    string result = "";
    for(int i = 0; i < count; i++)
        result = result + symbol;
    return result;
}

// 回傳一個 Unicode 字元在終端機上佔幾格：中日韓文字與全形符號佔 2 格，其他佔 1 格
static int charWidth(unsigned int code)
{
    if((code >= 0x1100 && code <= 0x115F) || (code >= 0x2E80 && code <= 0xA4CF)
       || (code >= 0xAC00 && code <= 0xD7A3) || (code >= 0xF900 && code <= 0xFAFF)
       || (code >= 0xFE30 && code <= 0xFE4F) || (code >= 0xFF00 && code <= 0xFF60)
       || (code >= 0xFFE0 && code <= 0xFFE6) || code >= 0x20000)
        return 2;
    return 1;
}

// 從 text 的第 pos 個位元組開始讀一個「單位」：一個 UTF-8 字元或一整段顏色控制碼。
// 讀到的內容放進 piece，回傳它在終端機上佔幾格，並把 pos 移到下一個單位。
static int readPiece(const string& text, size_t& pos, string& piece)
{
    unsigned char c = text[pos];

    // 若是顏色控制碼（\033[ ... m），則整段一起讀，寬度是 0
    if(c == 27)
    {
        size_t end = text.find('m', pos);
        if(end == string::npos)
            end = text.length() - 1;
        piece = text.substr(pos, end - pos + 1);
        pos = end + 1;
        return 0;
    }

    // UTF-8：由第一個位元組判斷這個字元佔幾個位元組
    int bytes = 1;
    unsigned int code = c;
    if(c >= 0xF0)
    {
        bytes = 4;
        code = c & 0x07;
    }
    else if(c >= 0xE0)
    {
        bytes = 3;
        code = c & 0x0F;
    }
    else if(c >= 0xC0)
    {
        bytes = 2;
        code = c & 0x1F;
    }
    for(int i = 1; i < bytes && pos + i < text.length(); i++)
        code = (code << 6) | (static_cast<unsigned char>(text[pos + i]) & 0x3F);

    piece = text.substr(pos, bytes);
    pos = pos + bytes;
    return charWidth(code);
}

// 取得終端機視窗大小（幾欄、幾列）；取不到時（例如輸出被導向檔案）用 80 x 24
static void getTerminalSize(int& columns, int& rows)
{
    columns = 80;
    rows = 24;
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if(GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info))
    {
        columns = info.srWindow.Right - info.srWindow.Left + 1;
        rows = info.srWindow.Bottom - info.srWindow.Top + 1;
    }
#else
    struct winsize size;
    if(ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0)
    {
        columns = size.ws_col;
        rows = size.ws_row;
    }
#endif
}

// 一行最多可以塗幾格：Windows 的終端機寫滿最後一格會立刻換行（多出一行空行），所以留最後一格
static int usableColumns(int columns)
{
#ifdef _WIN32
    return columns - 1;
#else
    return columns;
#endif
}

// 這次畫面內容要用幾格寬：最多 MAX_SCREEN_WIDTH，視窗太窄時縮小，避免文字超出視窗而跑版
// 分兩欄時，暫時把「畫面寬度」改成某一欄的寬度（0 表示不改）
static int widthOverride = 0;

// 分兩欄時，元件不直接印出，而是把每一行存進這裡，最後再左右合併印出（nullptr 表示直接印出）
static vector<string>* captureLines = nullptr;

// 記錄彩色地圖畫在畫面上的哪裡，玩家點擊時才知道點到地圖的哪一格
static int outputRow = 0;          // 清空畫面後已經印了幾行（游標在第幾行）
static int mapScreenRow = -1;      // 彩色地圖第一行是畫面的第幾行；-1 表示畫面上沒有彩色地圖
static int mapCaptureIndex = -1;   // 兩欄排版時，地圖從左欄暫存的第幾行開始
static int mapLineCount = 0;       // 彩色地圖有幾行
static int mapPixelWidth = 0;      // 彩色地圖有幾欄

static int screenWidth()
{
    if(widthOverride > 0)
        return widthOverride;
    int columns = 0;
    int rows = 0;
    getTerminalSize(columns, rows);
    // 左右各扣掉 MARGIN，再多留 1 格當安全空間（少數符號在某些終端機會佔 2 格）
    int width = usableColumns(columns) - 1 - 2 * static_cast<int>(MARGIN.length());
    if(width > MAX_SCREEN_WIDTH)
        width = MAX_SCREEN_WIDTH;
    if(width < 30)
        width = 30;
    return width;
}

// 一整行底色的空白。
// 為什麼要自己塗：有些終端機「清空畫面時鋪的底色」和「文字的背景色」會有色差，
// 所以每一行都先用同樣底色的空白塗滿整行，整個畫面的顏色才會一致。
static string blankRow()
{
    if(!colorEnabled)
        return "";
    int columns = 0;
    int rows = 0;
    getTerminalSize(columns, rows);
    return repeatSymbol(" ", usableColumns(columns));
}

// 先把這一行塗滿底色，再用 \r 讓游標回到行首，接著印出內容。
// 先塗再寫的好處：就算某個符號的寬度算錯，底色也一定是滿的，文字也不會被擠到下一行
static void beginLine(const string& content)
{
    if(colorEnabled)
        cout << blankRow() << "\r";
    cout << content;
}

// 印出一整行（左邊自動加上 MARGIN），整行都是底色，然後換行
static void emitLine(const string& content)
{
    // 若正在收集某一欄的內容，則先存起來，不印出
    if(captureLines != nullptr)
    {
        captureLines->push_back(content);
        return;
    }
    beginLine(MARGIN + content);
    cout << "\n";
    outputRow++;
}

// 印出很多行，每一行前面加上 firstPrefix（第一行）或 restPrefix（其餘行）
static void printLines(const string& firstPrefix, const string& restPrefix,
                       const string& text, int width)
{
    vector<string> lines = wrapText(text, width);
    for(int i = 0; i < static_cast<int>(lines.size()); i++)
    {
        if(i == 0)
            emitLine(firstPrefix + lines[i]);
        else
            emitLine(restPrefix + lines[i]);
    }
}

// 把一行文字置中印出
static void printCentered(const string& text)
{
    int space = (screenWidth() - displayWidth(text)) / 2;
    if(space < 0)
        space = 0;
    emitLine(repeatSymbol(" ", space) + text);
}

// 一條兩端有星星的裝飾線：✧ ──────── ✧
static void printStarLine()
{
    emitLine(paint("✧ ", theme().ornament, false)
             + paint(repeatSymbol("─", screenWidth() - 4), theme().line, false)
             + paint(" ✧", theme().ornament, false));
}

// =====================================================================
// 文字寬度與換行
// =====================================================================

int displayWidth(const string& text)
{
    int width = 0;
    size_t pos = 0;
    string piece;
    while(pos < text.length())
        width = width + readPiece(text, pos, piece);
    return width;
}

// 是否是英文單字中的字元（英文字母、數字，以及檔名、網址常見的 . _ - / ' 等）；
// 兩個這種字元之間不可以斷行，英文單字和檔名才不會被切成兩半
static bool isWordChar(const string& piece)
{
    if(piece.length() != 1)
        return false;
    char c = piece[0];
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')
           || c == '.' || c == '_' || c == '-' || c == '/' || c == '\'';
}

vector<string> wrapText(const string& text, int width)
{
    vector<string> lines;
    string current = "";      // 目前這一行的內容
    int currentWidth = 0;     // 目前這一行佔幾格
    string activeStyle = "";  // 目前生效中的顏色控制碼（換行後要在下一行開頭補上，顏色才會延續）

    // 這一行中「最後一個可以斷行的位置」：英文單字太長放不下時，從這裡整個單字移到下一行
    size_t breakPos = 0;
    int breakWidth = 0;
    string breakStyle = "";
    bool previousIsWord = false;

    size_t pos = 0;
    string piece;
    while(pos < text.length())
    {
        // 若遇到換行符號，則結束目前這一行
        if(text[pos] == '\n')
        {
            lines.push_back(current);
            current = activeStyle;
            currentWidth = 0;
            breakPos = 0;
            previousIsWord = false;
            pos++;
            continue;
        }

        int w = readPiece(text, pos, piece);

        // 若是顏色控制碼，則記住目前的顏色，直接接在後面（不佔格）
        if(w == 0 && piece.length() > 0 && piece[0] == 27)
        {
            if(piece == "\033[0m")
                activeStyle = piece;
            else
                activeStyle = activeStyle + piece;
            current = current + piece;
            continue;
        }

        bool isWord = isWordChar(piece);
        // 若前一個字和這個字不是同一個英文單字，則這裡可以斷行
        if(!(previousIsWord && isWord))
        {
            breakPos = current.length();
            breakWidth = currentWidth;
            breakStyle = activeStyle;
        }

        // 若再加這個字會超過寬度，則先換行
        if(currentWidth + w > width && currentWidth > 0)
        {
            // 若正在一個英文單字中間，而且這個單字前面有可以斷行的地方，則把整個單字移到下一行
            if(previousIsWord && isWord && breakWidth > 0)
            {
                lines.push_back(current.substr(0, breakPos));
                current = breakStyle + current.substr(breakPos);
                currentWidth = currentWidth - breakWidth;
            }
            else
            {
                lines.push_back(current);
                current = activeStyle;
                currentWidth = 0;
            }
            breakPos = 0;
            breakWidth = 0;
            // 若移下來的單字加上這個字還是太長（單字比整行還長），則只好從單字中間斷開
            if(currentWidth + w > width && currentWidth > 0)
            {
                lines.push_back(current);
                current = activeStyle;
                currentWidth = 0;
            }
            // 若新的一行開頭是斷行留下的空白，則不要（行首不留空白比較整齊）
            if(piece == " " && currentWidth == 0)
            {
                previousIsWord = false;
                continue;
            }
        }

        current = current + piece;
        currentWidth = currentWidth + w;
        previousIsWord = isWord;
    }
    lines.push_back(current);

    // 每一行結尾都恢復成基本樣式，避免顏色延伸到同一行右邊的其他內容（例如兩欄的右欄）
    if(colorEnabled)
    {
        for(int i = 0; i < static_cast<int>(lines.size()); i++)
            lines[i] = lines[i] + baseStyle();
    }
    return lines;
}

// =====================================================================
// 頁面紀錄：讓畫面可以「像網頁一樣」跟著視窗大小重畫
//
// 每個畫面元件（標題、文字框、選項……）印出時，同時記在 pageLog 裡。
// 等玩家輸入的時候，程式每 0.1 秒檢查一次視窗大小；若大小改變了，
// 就清空畫面，依照 pageLog 用新的寬度把這一頁從頭再畫一次。
// clearScreen() 換頁時會把紀錄清空。
// =====================================================================

// 元件種類
enum PageItemKind
{
    ITEM_LOGO,      // 開頭大標題
    ITEM_DIVIDER,   // 分隔線
    ITEM_HEADER,    // 頁面標題列
    ITEM_SECTION,   // 小節標題
    ITEM_TEXT,      // 一段文字
    ITEM_BOX,       // 文字框
    ITEM_OPTION,    // 選項
    ITEM_LIST,      // 清單中的一項
    ITEM_FIELD,     // 欄位名稱＋內容
    ITEM_BLANK,     // 空行
    ITEM_NOTE,      // 輸入錯誤的提示
    ITEM_ANSWER,    // 已經回答完的輸入（提示＋玩家輸入的內容）
    ITEM_COLUMNS_BEGIN,   // 兩欄區塊開始（後面的元件放左欄）
    ITEM_COLUMNS_NEXT,    // 換到右欄
    ITEM_COLUMNS_END,     // 兩欄區塊結束
    ITEM_MAP              // 地圖（text1 是彩色地圖、text2 是文字版地圖，每行用 \n 隔開）
};

// 畫過的一個元件；text1、text2、number 依種類存放需要的資料
struct PageItem
{
    PageItemKind kind;
    string text1;
    string text2;
    int number;
};

static vector<PageItem> pageLog;     // 這一頁畫過的元件
static bool waitingInput = false;    // 現在是否正在等玩家輸入
static bool waitingEnter = false;    // 等的是「按 Enter 繼續」還是一般輸入
static string waitingPrompt = "";    // 一般輸入的提示文字
static bool interactive = false;     // 是否是真的終端機（用檔案餵輸入測試時不需要偵測視窗大小）
static bool collecting = false;      // 是否在兩欄區塊中（區塊中的元件先記下來，結束時一起畫）

// 記下一個元件
static void record(PageItemKind kind, const string& text1, const string& text2, int number)
{
    PageItem item;
    item.kind = kind;
    item.text1 = text1;
    item.text2 = text2;
    item.number = number;
    pageLog.push_back(item);
}

// =====================================================================
// 各元件實際畫出來的方式（依照「現在」的視窗寬度排版）
// =====================================================================

static void drawBlank()
{
    emitLine("");
}

static void drawLogo()
{
    // R"( ... )" 是 C++11 的原始字串，裡面的反斜線不用寫成 \\，圖案才不會跑掉
    string logo = R"( _   _ _______ _    _   _                      __  __
| \ | |__   __| |  | | | |                    |  \/  |
|  \| |  | |  | |  | | | |     _____   _____  | \  / | __ _ _ __
| . ` |  | |  | |  | | | |    / _ \ \ / / _ \ | |\/| |/ _` | '_ \
| |\  |  | |  | |__| | | |___| (_) \ V /  __/ | |  | | (_| | |_) |
|_| \_|  |_|   \____/  |______\___/ \_/ \___| |_|  |_|\__,_| .__/
                                                           | |
                                                           |_|)";

    drawBlank();
    printCentered(paint("⋆      ✦            ✧          ⋆             ✦      ⋆", theme().ornament, false));
    drawBlank();
    vector<string> lines = wrapText(logo, 1000);   // 只依照換行符號切開，不自動換行

    // 若視窗太窄放不下圖案，則改成顯示一行文字標題，避免圖案被切斷
    int logoWidth = 0;
    for(int i = 0; i < static_cast<int>(lines.size()); i++)
    {
        if(displayWidth(lines[i]) > logoWidth)
            logoWidth = displayWidth(lines[i]);
    }
    if(logoWidth > screenWidth())
        printCentered(paint("N T U   L O V E   M A P", theme().accent, true));
    else
    {
        // 整個圖案當成一塊置中（每行前面補一樣多的空白，圖案才不會歪掉）
        string indent = repeatSymbol(" ", (screenWidth() - logoWidth) / 2);
        for(int i = 0; i < static_cast<int>(lines.size()); i++)
            emitLine(indent + paint(lines[i], theme().accent, true));
    }
    drawBlank();
    printCentered(paint("✧        ⋆          ✦          ⋆        ✧", theme().ornament, false));
}

static void drawDivider()
{
    emitLine(paint(repeatSymbol("─", screenWidth()), theme().line, false));
}

static void drawHeader(const string& title)
{
    printStarLine();
    vector<string> lines = wrapText(title, screenWidth() - 4);
    for(int i = 0; i < static_cast<int>(lines.size()); i++)
        printCentered(paint(lines[i], theme().accent, true));
    printStarLine();
}

static void drawSection(const string& title)
{
    drawBlank();
    printLines(paint("◇ ", theme().second, false), "  ",
               paint(title, theme().second, true), screenWidth() - 2);
}

static void drawText(const string& text)
{
    printLines("", "", text, screenWidth());
}

static void drawBox(const string& label, const string& text)
{
    int width = screenWidth();
    int inner = width - 4;   // 扣掉左右的「│ 」「 │」
    int topLine = width - 5 - displayWidth(label);
    if(topLine < 1)
        topLine = 1;

    // 上框：╭─ 標題 ──────╮
    emitLine(paint("╭─ ", theme().muted, false) + paint(label, theme().second, true)
             + paint(" " + repeatSymbol("─", topLine) + "╮", theme().muted, false));

    // 內容：每行補空白到同樣寬度，右邊框才會對齊
    vector<string> lines = wrapText(text, inner);
    for(int i = 0; i < static_cast<int>(lines.size()); i++)
    {
        int padding = inner - displayWidth(lines[i]);
        emitLine(paint("│ ", theme().muted, false) + lines[i]
                 + repeatSymbol(" ", padding) + paint(" │", theme().muted, false));
    }

    // 下框：╰──────────╯
    emitLine(paint("╰" + repeatSymbol("─", width - 2) + "╯", theme().muted, false));
}

static void drawOption(int number, const string& text)
{
    string marker = "〔" + to_string(number) + "〕";
    int indent = 2 + displayWidth(marker) + 1;
    printLines("  " + paint(marker, theme().highlight, true) + " ", repeatSymbol(" ", indent),
               text, screenWidth() - indent);
}

static void drawListItem(const string& marker, const string& text)
{
    int indent = 2 + displayWidth(marker) + 1;
    printLines("  " + marker + " ", repeatSymbol(" ", indent), text, screenWidth() - indent);
}

static void drawField(const string& label, const string& value)
{
    // 欄位名稱統一佔 10 格，後面的內容才會上下對齊
    int space = 10 - displayWidth(label);
    if(space < 1)
        space = 1;
    string prefix = "  " + paint(label, theme().muted, false) + repeatSymbol(" ", space);
    printLines(prefix, repeatSymbol(" ", 12), value, screenWidth() - 12);
}

static void drawNote(const string& text)
{
    emitLine("  " + paint(text, theme().second, false));
}

// 輸入提示那一行的內容（不換行，游標停在最後，等玩家打字）
static string promptLine(const string& prompt)
{
    return MARGIN + paint("✦ ", theme().ornament, false) + prompt;
}

static void drawAnswer(const string& prompt, const string& answer)
{
    beginLine(promptLine(prompt) + answer);
    cout << "\n";
    outputRow++;
}

// 「按 Enter 繼續 ▼」那一行：靠右對齊
static void drawEnterHint()
{
    string hint = "按 Enter 繼續 ▼";
    int space = screenWidth() - displayWidth(hint);
    beginLine(MARGIN + repeatSymbol(" ", space) + paint("按 Enter 繼續 ", theme().highlight, false)
              + paint("▼", theme().ornament, false));
}

// 把用 \n 串起來的多行文字切開
static vector<string> splitLines(const string& text)
{
    vector<string> lines;
    if(text == "")
        return lines;
    size_t start = 0;
    while(true)
    {
        size_t end = text.find('\n', start);
        if(end == string::npos)
        {
            lines.push_back(text.substr(start));
            return lines;
        }
        lines.push_back(text.substr(start, end - start));
        start = end + 1;
    }
}

// 彩色地圖要幾格寬；不能畫彩色地圖時（沒有顏色、不是真的終端機）回傳 0
static int mapWidthNeeded(const string& picture)
{
    if(!colorEnabled || !interactive || picture == "")
        return 0;
    return displayWidth(splitLines(picture)[0]);
}

static void drawMap(const string& picture, const string& fallback)
{
    int width = mapWidthNeeded(picture);
    // 若可以畫彩色地圖，而且畫面夠寬，則畫彩色地圖，並記下它畫在第幾行
    if(width > 0 && screenWidth() >= width)
    {
        vector<string> lines = splitLines(picture);
        if(captureLines != nullptr)
            mapCaptureIndex = static_cast<int>(captureLines->size());
        else
            mapScreenRow = outputRow;
        mapLineCount = static_cast<int>(lines.size());
        mapPixelWidth = width;
        for(int i = 0; i < static_cast<int>(lines.size()); i++)
            emitLine(lines[i] + baseStyle());
        return;
    }
    // 否則畫文字版地圖：和以前一樣的編號選項
    vector<string> options = splitLines(fallback);
    for(int i = 0; i < static_cast<int>(options.size()); i++)
        drawOption(i + 1, options[i]);
}

// 依照紀錄畫出一個元件
static void drawPageItem(const PageItem& item)
{
    switch(item.kind)
    {
        case ITEM_LOGO:    drawLogo(); break;
        case ITEM_DIVIDER: drawDivider(); break;
        case ITEM_HEADER:  drawHeader(item.text1); break;
        case ITEM_SECTION: drawSection(item.text1); break;
        case ITEM_TEXT:    drawText(item.text1); break;
        case ITEM_BOX:     drawBox(item.text1, item.text2); break;
        case ITEM_OPTION:  drawOption(item.number, item.text1); break;
        case ITEM_LIST:    drawListItem(item.text1, item.text2); break;
        case ITEM_FIELD:   drawField(item.text1, item.text2); break;
        case ITEM_BLANK:   drawBlank(); break;
        case ITEM_NOTE:    drawNote(item.text1); break;
        case ITEM_ANSWER:  drawAnswer(item.text1, item.text2); break;
        case ITEM_MAP:     drawMap(item.text1, item.text2); break;
        default:           break;   // 兩欄區塊的標記由 drawPage() 處理
    }
}

// 把一段已經上色的文字補空白到 width 格（左欄每行補到一樣寬，右欄才會對齊）
static string padRight(const string& text, int width)
{
    int space = width - displayWidth(text);
    if(space < 0)
        space = 0;
    return text + repeatSymbol(" ", space);
}

// 畫出兩欄區塊：pageLog[begin] 是開始標記、[next] 是換欄標記、[end] 是結束標記
static void drawColumns(int begin, int next, int end)
{
    int width = screenWidth();

    // 決定兩欄寬度：右欄（狀態）至少 46 格，放得下好感度進度條；中間留 5 格放分隔線
    const int GAP = 5;
    int rightWidth = (width - GAP) * 2 / 5;
    if(rightWidth < 46)
        rightWidth = 46;
    int leftWidth = width - GAP - rightWidth;

    // 若左欄有彩色地圖，則左欄至少要和地圖一樣寬
    for(int i = begin + 1; i < next; i++)
    {
        int mapWidth = 0;
        if(pageLog[i].kind == ITEM_MAP)
            mapWidth = mapWidthNeeded(pageLog[i].text1);
        if(mapWidth > leftWidth)
        {
            leftWidth = mapWidth;
            rightWidth = width - GAP - leftWidth;
        }
    }

    // 若畫面不夠寬（或放了地圖後右欄太窄），則維持一欄：
    // 左欄的元件畫完接著畫右欄的元件，最後一樣用星形線收尾
    if(width < TWO_COLUMN_MIN_WIDTH || rightWidth < 46)
    {
        for(int i = begin + 1; i < end; i++)
            drawPageItem(pageLog[i]);
        drawBlank();
        printStarLine();
        return;
    }

    // 分別把左欄、右欄的元件「畫」進兩份暫存的行裡
    vector<string> left;
    vector<string> right;
    widthOverride = leftWidth;
    captureLines = &left;
    mapCaptureIndex = -1;
    for(int i = begin + 1; i < next; i++)
        drawPageItem(pageLog[i]);
    int leftMapIndex = mapCaptureIndex;   // 地圖在左欄的第幾行（-1 表示左欄沒有彩色地圖）
    mapCaptureIndex = -1;
    widthOverride = rightWidth;
    captureLines = &right;
    for(int i = next + 1; i < end; i++)
        drawPageItem(pageLog[i]);
    widthOverride = 0;
    captureLines = nullptr;

    // 一行一行左右合併印出，中間用一條淡色直線分隔
    int rowCount = static_cast<int>(left.size());
    if(static_cast<int>(right.size()) > rowCount)
        rowCount = static_cast<int>(right.size());
    string separator = "  " + paint("│", theme().line, false) + "  ";
    if(leftMapIndex >= 0)
        mapScreenRow = outputRow + leftMapIndex;
    for(int i = 0; i < rowCount; i++)
    {
        string leftPart = "";
        string rightPart = "";
        if(i < static_cast<int>(left.size()))
            leftPart = left[i];
        if(i < static_cast<int>(right.size()))
            rightPart = right[i];
        emitLine(padRight(leftPart, leftWidth) + separator + rightPart);
    }

    // 下方用和頁首一樣的星形線收尾：頁首線、中間直線、這條線組成「工」字形，
    // 把兩欄區塊和下面的輸入區分開
    emitLine(padRight("", leftWidth) + separator);
    printStarLine();
}

// 依照紀錄畫出 pageLog 中從 from 開始的所有元件（遇到兩欄區塊就整塊一起畫）
static void drawPage(int from)
{
    int i = from;
    while(i < static_cast<int>(pageLog.size()))
    {
        if(pageLog[i].kind != ITEM_COLUMNS_BEGIN)
        {
            drawPageItem(pageLog[i]);
            i++;
            continue;
        }
        // 找出這個兩欄區塊的換欄標記和結束標記
        int next = i;
        int end = i;
        for(int j = i + 1; j < static_cast<int>(pageLog.size()); j++)
        {
            if(pageLog[j].kind == ITEM_COLUMNS_NEXT && next == i)
                next = j;
            if(pageLog[j].kind == ITEM_COLUMNS_END)
            {
                end = j;
                break;
            }
        }
        // 若區塊還沒結束（理論上不會發生），則先不畫
        if(end == i)
            return;
        if(next == i)
            next = end;
        drawColumns(i, next, end);
        i = end + 1;
    }
}

// =====================================================================
// 終端機設定
// =====================================================================

// 清空畫面並把每一格都塗上底色（不清除頁面紀錄）
static void paintBackground()
{
    outputRow = 0;
    mapScreenRow = -1;
    if(colorEnabled)
    {
        int columns = 0;
        int rows = 0;
        getTerminalSize(columns, rows);
        string row = blankRow();
        cout << baseStyle() << "\033[2J\033[3J\033[H";
        for(int i = 0; i < rows; i++)
        {
            cout << row;
            if(i < rows - 1)
                cout << "\n";
        }
        cout << "\033[H" << flush;
        return;
    }
#ifdef _WIN32
    system("cls");
#else
    cout << "\033[2J\033[3J\033[H" << flush;
#endif
}

// 視窗大小改變時：清空畫面，依照紀錄用新的寬度重畫整頁，最後畫回正在等待的輸入提示
static void redrawPage()
{
    paintBackground();
    drawPage(0);
    if(waitingInput)
    {
        if(waitingEnter)
            drawEnterHint();
        else
            beginLine(promptLine(waitingPrompt));
    }
    cout << flush;
}

void moveToProgramFolder(const string& programPath)
{
    // 若在目前的資料夾就找得到資料檔，則不用切換
    ifstream test((DATA_FOLDER + "intro.txt").c_str());
    if(test)
        return;
    // 執行檔的路徑（例如 /Users/xxx/PD_NTU_LOVE_MAP/NTULoveMap）去掉最後的檔名，就是它所在的資料夾
    size_t slash = programPath.find_last_of("/\\");
    if(slash == string::npos)
        return;
    string folder = programPath.substr(0, slash);
    if(folder == "")
        folder = "/";
#ifdef _WIN32
    _chdir(folder.c_str());
#else
    if(chdir(folder.c_str()) != 0)
    {
        // 切換失敗就維持原樣，之後讀檔時會顯示「找不到資料檔」
    }
#endif
}

void initConsole()
{
#ifdef _WIN32
    // 若在 Windows 上執行，則把終端機的輸出、輸入都設定成 UTF-8（等同手動輸入 chcp 65001）
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    // 讓 Windows 終端機看得懂顏色控制碼（Windows 10 以後支援）；若開啟失敗，則不使用顏色
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if(!GetConsoleMode(output, &mode) || !SetConsoleMode(output, mode | 0x0004))
        colorEnabled = false;   // 0x0004 = ENABLE_VIRTUAL_TERMINAL_PROCESSING

    // 若輸入來自真的終端機視窗（不是檔案），則等待輸入時要偵測視窗大小
    DWORD inputMode = 0;
    interactive = GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &inputMode);
#else
    interactive = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);
#endif
    clearScreen();
}

static void leaveMouseMode();

void restoreConsole(bool clear)
{
    leaveMouseMode();   // 若還在等地圖點擊（例如發生錯誤），則先關掉滑鼠回報
    // 若有用顏色，則先恢復成終端機原本的顏色
    if(colorEnabled)
        cout << "\033[0m" << flush;
    if(!clear)
        return;
#ifdef _WIN32
    system("cls");
#else
    cout << "\033[2J\033[3J\033[H" << flush;
#endif
}

void clearScreen()
{
    pageLog.clear();   // 換新的一頁，之前的紀錄不再需要
    paintBackground();
}

// =====================================================================
// 畫面元件（對外的函式：先記下來，再畫出來）
// =====================================================================

// 記下一個元件並畫出來；若在兩欄區塊中，則先只記下來，等區塊結束再一起畫
static void addItem(PageItemKind kind, const string& text1, const string& text2, int number)
{
    record(kind, text1, text2, number);
    if(!collecting)
        drawPageItem(pageLog.back());
}

void printLogo()
{
    addItem(ITEM_LOGO, "", "", 0);
}

void printDivider()
{
    addItem(ITEM_DIVIDER, "", "", 0);
}

void printHeader(const string& title)
{
    addItem(ITEM_HEADER, title, "", 0);
}

void printSection(const string& title)
{
    addItem(ITEM_SECTION, title, "", 0);
}

void printText(const string& text)
{
    addItem(ITEM_TEXT, text, "", 0);
}

void printBox(const string& label, const string& text)
{
    addItem(ITEM_BOX, label, text, 0);
}

void printOption(int number, const string& text)
{
    addItem(ITEM_OPTION, text, "", number);
}

void printItem(const string& marker, const string& text)
{
    addItem(ITEM_LIST, marker, text, 0);
}

void printField(const string& label, const string& value)
{
    addItem(ITEM_FIELD, label, value, 0);
}

void printBlankLine()
{
    addItem(ITEM_BLANK, "", "", 0);
}

void printMap(const vector<string>& picture, const vector<string>& fallback)
{
    // 多行文字用 \n 串起來存進一個元件，重畫時再切開
    string pictureText = "";
    for(int i = 0; i < static_cast<int>(picture.size()); i++)
        pictureText = pictureText + (i > 0 ? "\n" : "") + picture[i];
    string fallbackText = "";
    for(int i = 0; i < static_cast<int>(fallback.size()); i++)
        fallbackText = fallbackText + (i > 0 ? "\n" : "") + fallback[i];
    addItem(ITEM_MAP, pictureText, fallbackText, 0);
}

string rgbColor(int r, int g, int b, bool background)
{
    if(!colorEnabled)
        return "";
    Color c;
    c.r = r;
    c.g = g;
    c.b = b;
    // 256 色表的 16~231 是 6 x 6 x 6 的顏色方塊：每個顏色分成 0~5 六級
    c.code = 16 + 36 * ((r * 5 + 127) / 255) + 6 * ((g * 5 + 127) / 255) + (b * 5 + 127) / 255;
    return colorCode(background ? 48 : 38, c);
}

void beginTwoColumns()
{
    record(ITEM_COLUMNS_BEGIN, "", "", 0);
    collecting = true;
}

void nextColumn()
{
    record(ITEM_COLUMNS_NEXT, "", "", 0);
}

void endTwoColumns()
{
    // 從最後一個「開始」標記起，把整個兩欄區塊畫出來
    int begin = static_cast<int>(pageLog.size()) - 1;
    while(begin >= 0 && pageLog[begin].kind != ITEM_COLUMNS_BEGIN)
        begin--;
    record(ITEM_COLUMNS_END, "", "", 0);
    collecting = false;
    if(begin >= 0)
        drawPage(begin);
}

string heartBar(int value, int max)
{
    // 若 max 不合理，則避免除以 0
    int filled = 0;
    if(max > 0)
        filled = value * BAR_LENGTH / max;
    if(filled < 0)
        filled = 0;
    if(filled > BAR_LENGTH)
        filled = BAR_LENGTH;

    // 第一欄：數值，靠右對齊成固定寬度（例如「 30 / 100」），後面的進度條才會上下對齊
    string number = to_string(value);
    string numberColumn = repeatSymbol(" ", 3 - static_cast<int>(number.length())) + number
                          + paint(" / " + to_string(max), theme().muted, false);

    // 第二欄：進度條。█ 是已累積（玫瑰色）、░ 是還沒累積（淡色）；方塊比愛心大、各種字型都清楚
    return numberColumn + "   " + paint("♥ ", theme().accent, false)
           + paint(repeatSymbol("█", filled), theme().accent, false)
           + paint(repeatSymbol("░", BAR_LENGTH - filled), theme().line, false);
}

string accentText(const string& text)
{
    return paint(text, theme().accent, true);
}

string highlightText(const string& text)
{
    return paint(text, theme().highlight, true);
}

string mutedText(const string& text)
{
    return paint(text, theme().muted, false);
}

// =====================================================================
// 輸入
// =====================================================================

// 在 milliseconds 毫秒內，玩家是否已經輸入完一行（按下 Enter）
static bool inputReady(int milliseconds)
{
#ifdef _WIN32
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    if(WaitForSingleObject(input, milliseconds) != WAIT_OBJECT_0)
        return false;
    // 若等到的是按鍵，則交給 getline 讀；若是其他事件（視窗大小、滑鼠、切換視窗），則丟掉繼續等
    INPUT_RECORD event;
    DWORD count = 0;
    if(PeekConsoleInputW(input, &event, 1, &count) && count > 0 && event.EventType != KEY_EVENT)
    {
        ReadConsoleInputW(input, &event, 1, &count);
        return false;
    }
    return true;
#else
    // select()：最多等 milliseconds 毫秒，看看標準輸入有沒有東西可以讀
    fd_set inputSet;
    FD_ZERO(&inputSet);
    FD_SET(STDIN_FILENO, &inputSet);
    // 微秒（tv_usec）不能超過 999999，所以超過 1 秒的部分放在秒（tv_sec）
    struct timeval timeout;
    timeout.tv_sec = milliseconds / 1000;
    timeout.tv_usec = (milliseconds % 1000) * 1000;
    return select(STDIN_FILENO + 1, &inputSet, nullptr, nullptr, &timeout) > 0;
#endif
}

#ifdef _WIN32
// Windows 的終端機視窗：用 ReadConsoleW 讀一行（UTF-16），再轉成 UTF-8 字串。
// 為什麼不用 getline(cin)：舊版 Windows 終端機切成 UTF-8（65001）後，cin 讀到中文會讀到空的，
// 程式會以為「輸入結束」而中止，雙擊執行時視窗就直接消失（VS Code 終端機沒有這個問題）
static bool readConsoleLine(string& line)
{
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    wstring wide = L"";
    wchar_t buffer[256];
    // 一次最多讀 256 個字；若這一行比較長，則繼續讀，直到讀到 Enter（\n）為止
    while(wide.find(L'\n') == wstring::npos)
    {
        DWORD count = 0;
        if(!ReadConsoleW(input, buffer, 256, &count, nullptr) || count == 0)
            return false;
        wide.append(buffer, count);
    }
    wide = wide.substr(0, wide.find_first_of(L"\r\n"));   // 去掉結尾的 \r\n

    // 先算出轉成 UTF-8 要幾個位元組，再真正轉換
    int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.length()),
                                   nullptr, 0, nullptr, nullptr);
    line = string(size, '\0');
    if(size > 0)
        WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.length()),
                            &line[0], size, nullptr, nullptr);
    return true;
}
#endif

// 等玩家輸入一行；等待期間若視窗大小改變，則重畫整頁。讀不到輸入時回傳 false
static bool waitForLine(string& line)
{
    if(interactive)
    {
        int lastColumns = 0;
        int lastRows = 0;
        getTerminalSize(lastColumns, lastRows);
        while(!inputReady(100))
        {
            int columns = 0;
            int rows = 0;
            getTerminalSize(columns, rows);
            // 若視窗大小和上次不同，則重畫整頁
            if(columns != lastColumns || rows != lastRows)
            {
                lastColumns = columns;
                lastRows = rows;
                redrawPage();
            }
        }
    }
    waitingInput = false;
#ifdef _WIN32
    // 若在 Windows 的終端機視窗，則改用 readConsoleLine()，中文才讀得到
    if(interactive)
        return readConsoleLine(line);
#endif
    if(!getline(cin, line))
        return false;
    return true;
}

void waitBeforeExit()
{
#ifdef _WIN32
    // 雙擊執行檔時，程式一結束視窗就會關閉，看不到錯誤訊息，所以先等玩家按 Enter
    if(interactive)
    {
        cout << endl << "按 Enter 關閉視窗……" << flush;
        string line;
        waitForLine(line);
    }
#endif
}

string readLine(const string& prompt) noexcept(false)
{
    beginLine(promptLine(prompt));
    cout << flush;
    waitingInput = true;
    waitingEnter = false;
    waitingPrompt = prompt;

    string line;
    // 若已經讀不到輸入（例如用測試檔餵輸入時檔案讀完了），則丟出例外結束遊戲，避免無窮迴圈
    if(!waitForLine(line))
        throw runtime_error("輸入已結束，遊戲中止");
    line = trim(line);
    record(ITEM_ANSWER, prompt, line, 0);   // 記下這次的回答，重畫時才會出現
    return line;
}

void waitEnter() noexcept(false)
{
    // 乙女遊戲常見的右下角「▼」：提示玩家按下 Enter 繼續
    printBlankLine();
    drawEnterHint();
    cout << flush;
    waitingInput = true;
    waitingEnter = true;

    string line;
    if(!waitForLine(line))
        throw runtime_error("輸入已結束，遊戲中止");
    if(CLEAR_ON_ENTER)
        clearScreen();
}

int readNumber(const string& prompt, int min, int max) noexcept(false)
{
    while(true)
    {
        string line = readLine(prompt);
        try
        {
            size_t used = 0;
            int number = stoi(line, &used);   // 不是數字時丟出 invalid_argument
            if(used != line.length())
                throw invalid_argument("extra characters");
            if(number < min || number > max)
                throw out_of_range("not in range");
            return number;
        }
        // invalid_argument 和 out_of_range 都繼承自 logic_error，所以用一個 catch 就能接住兩種
        catch(const logic_error& e)
        {
            string note = "請輸入 " + to_string(min) + " 到 " + to_string(max) + " 之間的數字";
            record(ITEM_NOTE, note, "", 0);
            drawNote(note);
        }
    }
}

// =====================================================================
// 地圖點擊
//
// 平常的輸入要按 Enter 才讀得到；點地圖時改成「按一個鍵就讀一個鍵」，並請終端機回報滑鼠點擊：
//   Mac / Linux：用 termios 關掉「整行輸入」與回顯，再送出 \033[?1000h\033[?1006h，
//                終端機就會在點擊時送來一串文字 \033[<0;欄;行M
//   Windows：    用 SetConsoleMode 開啟滑鼠輸入（並關掉「快速編輯」，否則點擊會變成反白選取），
//                再用 ReadConsoleInputW 讀到 MOUSE_EVENT
// 讀完一定要恢復原狀，否則遊戲結束後終端機會怪怪的（打字看不到、滑鼠亂跳出文字）
// =====================================================================

#ifdef _WIN32
static DWORD savedInputMode = 0;
static bool mouseModeOn = false;

// 按 Ctrl+C 關閉時，先把輸入模式恢復原狀，再交給 Windows 預設的處理（結束程式）
static BOOL WINAPI handleControlKey(DWORD type)
{
    if(mouseModeOn)
        SetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), savedInputMode);
    return FALSE;
}

static void enterMouseMode()
{
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    GetConsoleMode(input, &savedInputMode);
    // 0x0010 = 滑鼠輸入、0x0008 = 視窗大小事件、0x0080 = 讓「快速編輯」的設定生效；
    // 關掉 0x0040 快速編輯（點擊會變成選取文字）與 0x0200 VT 輸入（滑鼠會變成文字而不是事件）
    DWORD mode = (savedInputMode | 0x0010 | 0x0008 | 0x0080) & ~static_cast<DWORD>(0x0040 | 0x0200);
    SetConsoleMode(input, mode);
    SetConsoleCtrlHandler(handleControlKey, TRUE);
    mouseModeOn = true;
}

static void leaveMouseMode()
{
    if(!mouseModeOn)
        return;
    // 丟掉還沒讀的輸入事件（例如滑鼠放開、按鍵放開），才不會跑到下一次輸入裡
    FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
    SetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), savedInputMode);
    SetConsoleCtrlHandler(handleControlKey, FALSE);
    mouseModeOn = false;
}
#else
static struct termios savedTermios;
static volatile sig_atomic_t mouseModeOn = 0;

static void leaveMouseMode()
{
    if(!mouseModeOn)
        return;
    // 這裡可能在 Ctrl+C 的處理函式中執行，所以用 write() 而不是 cout
    const char* off = "\033[?1006l\033[?1000l";
    if(write(STDOUT_FILENO, off, strlen(off)) < 0)
    {
        // 寫不出去也沒關係，至少把鍵盤設定恢復
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &savedTermios);
    tcflush(STDIN_FILENO, TCIFLUSH);   // 丟掉還沒讀的輸入（例如晚到的滑鼠訊號），才不會跑到下一次輸入裡
    mouseModeOn = 0;
}

// 按 Ctrl+C 中止時：先恢復終端機設定，再用系統預設的方式結束程式
static void handleInterrupt(int signalNumber)
{
    leaveMouseMode();
    signal(signalNumber, SIG_DFL);
    raise(signalNumber);
}

static void enterMouseMode()
{
    tcgetattr(STDIN_FILENO, &savedTermios);
    struct termios raw = savedTermios;
    raw.c_lflag = raw.c_lflag & ~(ICANON | ECHO);   // 不用按 Enter、打的字不顯示
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    signal(SIGINT, handleInterrupt);
    signal(SIGTERM, handleInterrupt);
    mouseModeOn = 1;
    cout << "\033[?1000h\033[?1006h" << flush;   // 開啟滑鼠點擊回報（SGR 格式）
}

// 讀一個位元組；waitMilliseconds 內沒有東西時回傳 false
static bool readByte(char& c, int waitMilliseconds)
{
    if(!inputReady(waitMilliseconds))
        return false;
    return read(STDIN_FILENO, &c, 1) == 1;
}
#endif

// 終端機的第 screenColumn 欄、第 screenRow 行（從 0 開始，以目前看得到的視窗為準）
// 換算成地圖的第幾欄、第幾行；沒有點在彩色地圖上時回傳 false
static bool screenToMap(int screenColumn, int screenRow, int& column, int& row)
{
    if(mapScreenRow < 0)
        return false;
    int columns = 0;
    int rows = 0;
    getTerminalSize(columns, rows);
    // 若這一頁比視窗還長，則畫面已經往上捲了幾行（游標停在最後一行）
    int scrolled = outputRow - (rows - 1);
    if(scrolled < 0)
        scrolled = 0;
    column = screenColumn - static_cast<int>(MARGIN.length());
    row = screenRow - (mapScreenRow - scrolled);
    return column >= 0 && column < mapPixelWidth && row >= 0 && row < mapLineCount;
}

// 若視窗大小改變，則重畫整頁
static void redrawIfResized(int& lastColumns, int& lastRows)
{
    int columns = 0;
    int rows = 0;
    getTerminalSize(columns, rows);
    if(columns != lastColumns || rows != lastRows)
    {
        lastColumns = columns;
        lastRows = rows;
        redrawPage();
    }
}

// 等待一次點擊或數字鍵；結果放進 result
static void waitMapClick(int maxNumber, MapInput& result) noexcept(false)
{
    int lastColumns = 0;
    int lastRows = 0;
    getTerminalSize(lastColumns, lastRows);
#ifdef _WIN32
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    while(true)
    {
        if(WaitForSingleObject(input, 100) != WAIT_OBJECT_0)
        {
            redrawIfResized(lastColumns, lastRows);
            continue;
        }
        INPUT_RECORD event;
        DWORD count = 0;
        if(!ReadConsoleInputW(input, &event, 1, &count) || count == 0)
            throw runtime_error("輸入已結束，遊戲中止");

        // 按下數字鍵
        if(event.EventType == KEY_EVENT && event.Event.KeyEvent.bKeyDown)
        {
            wchar_t key = event.Event.KeyEvent.uChar.UnicodeChar;
            if(key >= L'1' && key <= L'9' && key - L'0' <= maxNumber)
            {
                result.number = key - L'0';
                return;
            }
        }
        // 按下滑鼠左鍵（dwEventFlags 是 0 表示「按下」，不是移動或捲動）
        if(event.EventType == MOUSE_EVENT && event.Event.MouseEvent.dwEventFlags == 0
           && (event.Event.MouseEvent.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED))
        {
            // 滑鼠位置是以整個緩衝區計算，要扣掉視窗目前捲到的位置
            CONSOLE_SCREEN_BUFFER_INFO info;
            GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info);
            int x = event.Event.MouseEvent.dwMousePosition.X - info.srWindow.Left;
            int y = event.Event.MouseEvent.dwMousePosition.Y - info.srWindow.Top;
            if(screenToMap(x, y, result.column, result.row))
                return;
        }
    }
#else
    while(true)
    {
        char c = 0;
        if(!inputReady(100))
        {
            redrawIfResized(lastColumns, lastRows);
            continue;
        }
        // 讀不到東西或按 Ctrl+D 表示輸入結束
        if(read(STDIN_FILENO, &c, 1) != 1 || c == 4)
            throw runtime_error("輸入已結束，遊戲中止");

        if(c >= '1' && c <= '9' && c - '0' <= maxNumber)
        {
            result.number = c - '0';
            return;
        }
        // 滑鼠點擊：\033[<按鍵;欄;行M（M 是按下、m 是放開；欄、行從 1 開始）
        if(c != 27)
            continue;
        string sequence = "";
        while(readByte(c, 50) && sequence.length() < 30)
        {
            sequence = sequence + c;
            // 控制碼的最後一個字是 @ 到 ~ 之間的字元（例如 M），讀到就結束
            if(sequence.length() > 1 && c >= '@' && c <= '~')
                break;
        }
        if(sequence.length() < 3 || sequence.substr(0, 2) != "[<" || sequence[sequence.length() - 1] != 'M')
            continue;
        int button = 0;
        int x = 0;
        int y = 0;
        if(sscanf(sequence.c_str(), "[<%d;%d;%dM", &button, &x, &y) != 3)
            continue;
        // 只要左鍵按下（button 是 0；加了 32 是拖曳、64 是滾輪）
        if((button & ~(4 | 8 | 16)) != 0)
            continue;
        if(screenToMap(x - 1, y - 1, result.column, result.row))
        {
            // 點擊會送兩次：按下（M）和放開（m）。等「放開」也收到再結束，
            // 否則關掉滑鼠模式後才到的「放開」會被當成文字印在畫面上（例如 ^[[<0;10;31m）
            string release = "";
            while(readByte(c, 300) && release.length() < 30)
            {
                release = release + c;
                if(c == 'm' || c == 'M')
                    break;
            }
            return;
        }
    }
#endif
}

MapInput readMapInput(const string& prompt, int maxNumber) noexcept(false)
{
    MapInput result;
    result.number = 0;
    result.column = -1;
    result.row = -1;

    // 若不能用滑鼠（測試檔輸入、沒有顏色）或選項超過 9 個，則改用一般的輸入編號
    if(!interactive || !colorEnabled || maxNumber > 9)
    {
        result.number = readNumber(prompt + "（輸入編號 1~" + to_string(maxNumber) + "）：",
                                   1, maxNumber);
        return result;
    }

    string fullPrompt = prompt + "（點擊地圖上的地點，或按數字鍵 1~" + to_string(maxNumber) + "）";
    beginLine(promptLine(fullPrompt));
    cout << flush;
    waitingInput = true;
    waitingEnter = false;
    waitingPrompt = fullPrompt;

    enterMouseMode();
    try
    {
        waitMapClick(maxNumber, result);
    }
    catch(...)
    {
        // 不管發生什麼事，都要先恢復終端機設定再把例外丟出去
        leaveMouseMode();
        waitingInput = false;
        throw;
    }
    leaveMouseMode();
    waitingInput = false;

    // 和一般輸入一樣，把這次的回答記下來並換行
    string answer = "（點擊地圖）";
    if(result.number > 0)
        answer = to_string(result.number);
    cout << answer;
    cout << "\n";
    outputRow++;
    record(ITEM_ANSWER, fullPrompt, answer, 0);
    return result;
}

// =====================================================================
// 即時操作的畫面（結局前的走路畫面）
//
// 和地圖點擊一樣用「按一個鍵就讀一個鍵」＋滑鼠回報（enterMouseMode），差別是：
//   - 等待有時間上限（沒按鍵時，走路畫面要把女主角換回站立的圖）
//   - 方向鍵也要讀：Mac / Linux 收到的是 \033[D（左）、\033[C（右）；
//     有些終端機（「應用程式游標鍵」模式）送 \033OD、\033OC，兩種都要認得
//   - 畫面不記進頁面紀錄，每次直接從左上角重畫
// =====================================================================

bool canUseLiveScreen()
{
    return interactive && colorEnabled;
}

void getScreenSize(int& columns, int& rows)
{
    getTerminalSize(columns, rows);
}

void beginLiveScreen()
{
    paintBackground();
    enterMouseMode();
    cout << "\033[?25l" << flush;   // 隱藏游標，重畫時才不會看到游標跳來跳去
}

void endLiveScreen()
{
    cout << "\033[?25h" << flush;   // 恢復顯示游標
    leaveMouseMode();
    clearScreen();
}

void drawLiveScreen(const vector<string>& lines)
{
    string out = baseStyle() + "\033[H";
    for(int i = 0; i < static_cast<int>(lines.size()); i++)
        out += baseStyle() + MARGIN + lines[i] + baseStyle() + "\033[K\n";
    out += baseStyle() + "\033[J";   // 清掉下面多的舊內容（用底色）
    cout << out << flush;
}

void pauseScreen(int milliseconds)
{
#ifdef _WIN32
    Sleep(milliseconds);
#else
    struct timespec t;
    t.tv_sec = milliseconds / 1000;
    t.tv_nsec = (milliseconds % 1000) * 1000000L;
    nanosleep(&t, nullptr);
#endif
}

LiveInput readLiveInput(int waitMilliseconds) noexcept(false)
{
    LiveInput result;
    result.key = LIVE_NONE;
    result.column = -1;
    result.row = -1;
#ifdef _WIN32
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD start = GetTickCount();
    while(true)
    {
        // 還可以等多久（其他事件，例如滑鼠移動、按鍵放開，也會讓等待結束，所以要扣掉已經等的時間）
        int left = waitMilliseconds - static_cast<int>(GetTickCount() - start);
        if(left < 0)
            left = 0;
        if(WaitForSingleObject(input, left) != WAIT_OBJECT_0)
            return result;
        INPUT_RECORD event;
        DWORD count = 0;
        if(!ReadConsoleInputW(input, &event, 1, &count) || count == 0)
            throw runtime_error("輸入已結束，遊戲中止");
        if(event.EventType == KEY_EVENT && event.Event.KeyEvent.bKeyDown)
        {
            WORD code = event.Event.KeyEvent.wVirtualKeyCode;
            wchar_t letter = event.Event.KeyEvent.uChar.UnicodeChar;
            if(code == VK_LEFT || letter == L'a' || letter == L'A')
                result.key = LIVE_LEFT;
            else if(code == VK_RIGHT || letter == L'd' || letter == L'D')
                result.key = LIVE_RIGHT;
            else if(code == VK_RETURN || code == VK_SPACE)
                result.key = LIVE_ENTER;
            else
                result.key = LIVE_OTHER;
            return result;
        }
        if(event.EventType == MOUSE_EVENT && event.Event.MouseEvent.dwEventFlags == 0
           && (event.Event.MouseEvent.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED))
        {
            CONSOLE_SCREEN_BUFFER_INFO info;
            GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info);
            result.key = LIVE_CLICK;
            result.column = event.Event.MouseEvent.dwMousePosition.X - info.srWindow.Left;
            result.row = event.Event.MouseEvent.dwMousePosition.Y - info.srWindow.Top;
            return result;
        }
    }
#else
    char c = 0;
    if(!inputReady(waitMilliseconds))
        return result;
    // 讀不到東西或按 Ctrl+D 表示輸入結束
    if(read(STDIN_FILENO, &c, 1) != 1 || c == 4)
        throw runtime_error("輸入已結束，遊戲中止");
    if(c == '\r' || c == '\n' || c == ' ')
        result.key = LIVE_ENTER;
    else if(c == 'a' || c == 'A')
        result.key = LIVE_LEFT;
    else if(c == 'd' || c == 'D')
        result.key = LIVE_RIGHT;
    else if(c != 27)
        result.key = LIVE_OTHER;
    else
    {
        // 控制碼：方向鍵或滑鼠
        string sequence = "";
        while(readByte(c, 50) && sequence.length() < 30)
        {
            sequence = sequence + c;
            if(sequence.length() > 1 && c >= '@' && c <= '~')
                break;
        }
        result.key = LIVE_OTHER;
        int button = 0;
        int x = 0;
        int y = 0;
        if(sequence.length() >= 2 && sequence[0] == '[' && sequence[1] == '<')
        {
            // 滑鼠：\033[<按鍵;欄;行M 是按下、最後是 m 是放開；只要左鍵按下
            if(sequence[sequence.length() - 1] == 'M'
               && sscanf(sequence.c_str(), "[<%d;%d;%dM", &button, &x, &y) == 3
               && (button & ~(4 | 8 | 16)) == 0)
            {
                result.key = LIVE_CLICK;
                result.column = x - 1;
                result.row = y - 1;
            }
            else
                result.key = LIVE_NONE;   // 滑鼠放開、移動：當作沒有按鍵
        }
        else if(sequence.length() >= 2 && (sequence[0] == '[' || sequence[0] == 'O'))
        {
            // 方向鍵：\033[D、\033OD，按著 Shift 時是 \033[1;2D；最後一個字 D 是左、C 是右
            char last = sequence[sequence.length() - 1];
            if(last == 'D')
                result.key = LIVE_LEFT;
            else if(last == 'C')
                result.key = LIVE_RIGHT;
        }
    }
    return result;
#endif
}
