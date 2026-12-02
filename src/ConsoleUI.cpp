#include <iostream>
#include <stdexcept>
#include <cstdlib>   // system()
#include "ConsoleUI.h"
#include "DataLoader.h"
#ifdef _WIN32
#include <windows.h>     // Windows：設定終端機編碼、顏色、取得視窗大小
#else
#include <sys/ioctl.h>   // Mac / Linux：取得終端機視窗大小
#include <unistd.h>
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
static int screenWidth()
{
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
    beginLine(MARGIN + content);
    cout << "\n";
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

vector<string> wrapText(const string& text, int width)
{
    vector<string> lines;
    string current = "";
    int currentWidth = 0;
    size_t pos = 0;
    string piece;

    while(pos < text.length())
    {
        // 若遇到換行符號，則結束目前這一行
        if(text[pos] == '\n')
        {
            lines.push_back(current);
            current = "";
            currentWidth = 0;
            pos++;
            continue;
        }
        int w = readPiece(text, pos, piece);
        // 若再加這個字會超過寬度，則先換行
        if(currentWidth + w > width && currentWidth > 0)
        {
            lines.push_back(current);
            current = "";
            currentWidth = 0;
        }
        current = current + piece;
        currentWidth = currentWidth + w;
    }
    lines.push_back(current);
    return lines;
}

// =====================================================================
// 終端機設定
// =====================================================================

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
#endif
    clearScreen();
}

void restoreConsole(bool clear)
{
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
    if(colorEnabled)
    {
        // 先清空畫面，再用底色的空白把每一格都塗滿，最後把游標移回左上角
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

// =====================================================================
// 畫面元件
// =====================================================================

void printLogo()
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

    printBlankLine();
    printCentered(paint("⋆      ✦            ✧          ⋆             ✦      ⋆", theme().ornament, false));
    printBlankLine();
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
    printBlankLine();
    printCentered(paint("✧        ⋆          ✦          ⋆        ✧", theme().ornament, false));
}

void printDivider()
{
    emitLine(paint(repeatSymbol("─", screenWidth()), theme().line, false));
}

void printHeader(const string& title)
{
    printStarLine();
    vector<string> lines = wrapText(title, screenWidth() - 4);
    for(int i = 0; i < static_cast<int>(lines.size()); i++)
        printCentered(paint(lines[i], theme().accent, true));
    printStarLine();
}

void printSection(const string& title)
{
    printBlankLine();
    printLines(paint("◇ ", theme().second, false), "  ",
               paint(title, theme().second, true), screenWidth() - 2);
}

void printText(const string& text)
{
    printLines("", "", text, screenWidth());
}

void printBox(const string& label, const string& text)
{
    int inner = screenWidth() - 4;   // 扣掉左右的「│ 」「 │」
    int labelWidth = displayWidth(label);
    int topLine = screenWidth() - 5 - labelWidth;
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
    emitLine(paint("╰" + repeatSymbol("─", screenWidth() - 2) + "╯", theme().muted, false));
}

void printOption(int number, const string& text)
{
    string marker = "〔" + to_string(number) + "〕";
    int indent = 2 + displayWidth(marker) + 1;
    printLines("  " + paint(marker, theme().highlight, true) + " ", repeatSymbol(" ", indent),
               text, screenWidth() - indent);
}

void printItem(const string& marker, const string& text)
{
    int indent = 2 + displayWidth(marker) + 1;
    printLines("  " + marker + " ", repeatSymbol(" ", indent), text, screenWidth() - indent);
}

void printField(const string& label, const string& value)
{
    // 欄位名稱統一佔 10 格，後面的內容才會上下對齊
    int space = 10 - displayWidth(label);
    if(space < 1)
        space = 1;
    string prefix = "  " + paint(label, theme().muted, false) + repeatSymbol(" ", space);
    printLines(prefix, repeatSymbol(" ", 12), value, screenWidth() - 12);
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

void printBlankLine()
{
    emitLine("");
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

string readLine(const string& prompt) noexcept(false)
{
    beginLine(MARGIN + paint("✦ ", theme().ornament, false) + prompt);
    cout << flush;
    string line;
    // 若已經讀不到輸入（例如用測試檔餵輸入時檔案讀完了），則丟出例外結束遊戲，避免無窮迴圈
    if(!getline(cin, line))
        throw runtime_error("輸入已結束，遊戲中止");
    return trim(line);
}

void waitEnter() noexcept(false)
{
    // 乙女遊戲常見的右下角「▼」：提示玩家按下 Enter 繼續
    string hint = "按 Enter 繼續 ▼";
    int space = screenWidth() - displayWidth(hint);
    printBlankLine();
    string hintLine = MARGIN + repeatSymbol(" ", space) + paint("按 Enter 繼續 ", theme().highlight, false)
                      + paint("▼", theme().ornament, false);
    beginLine(hintLine);
    cout << flush;
    string line;
    if(!getline(cin, line))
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
            emitLine("  " + paint("請輸入 " + to_string(min) + " 到 " + to_string(max) + " 之間的數字",
                                  theme().second, false));
        }
    }
}
