#include <iostream>
#include <stdexcept>
#include <cstdlib>   // system()
#include "ConsoleUI.h"
#include "DataLoader.h"
#ifdef _WIN32
#include <windows.h>   // 只有 Windows 才需要：設定終端機編碼與顏色
#endif
using namespace std;

// =====================================================================
// 外觀設定：想調整畫面只要改這幾個常數
// =====================================================================

// 分隔線的長度（所有線條都用這個長度，畫面才會整齊）
const int LINE_WIDTH = 40;

// 愛心條總共幾格
const int BAR_LENGTH = 10;

// 按 Enter 後是否清空畫面（除錯時想保留之前的畫面，可以改成 false）
const bool CLEAR_ON_ENTER = true;

// 是否使用顏色（若某台電腦的終端機出現 ←[35m 之類的怪字，改成 false 即可）
const bool USE_COLOR = true;

// 終端機顏色控制碼（ANSI escape code）：印出這串字，後面的文字就會變色
const string PINK = "\033[95m";
const string CYAN = "\033[96m";
const string YELLOW = "\033[93m";
const string GRAY = "\033[90m";
const string BOLD = "\033[1m";
const string RESET = "\033[0m";   // 恢復成原本的顏色

// 把文字加上顏色；若關閉顏色，則直接回傳原本的文字
string paint(const string& text, const string& colorCode)
{
    if(!USE_COLOR)
        return text;
    return colorCode + text + RESET;
}

// 把同一個符號重複 count 次（符號可能是中文字元，所以用 string 而不是 char）
string repeatSymbol(const string& symbol, int count)
{
    string result = "";
    for(int i = 0; i < count; i++)
        result = result + symbol;
    return result;
}

void initConsole()
{
#ifdef _WIN32
    // 若在 Windows 上執行，則把終端機的輸出、輸入都設定成 UTF-8（等同手動輸入 chcp 65001）
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    // 讓 Windows 終端機看得懂顏色控制碼（Windows 10 以後支援）
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if(GetConsoleMode(output, &mode))
        SetConsoleMode(output, mode | 0x0004);   // 0x0004 = ENABLE_VIRTUAL_TERMINAL_PROCESSING
#endif
}

void clearScreen()
{
#ifdef _WIN32
    system("cls");
#else
    // Mac / Linux：用終端機控制碼清空畫面並把游標移回左上角，不需要呼叫外部指令
    cout << "\033[2J\033[3J\033[H" << flush;
#endif
}

void printLogo()
{
    // R"( ... )" 是 C++11 的原始字串，裡面的反斜線不用寫成 \\，圖案才不會跑掉
    string logo = R"(
    _   __________  __   __                       __  ___
   / | / /_  __/ / / /  / /   ____ _   _____     /  |/  /___ _____
  /  |/ / / / / / / /  / /   / __ \ | / / _ \   / /|_/ / __ `/ __ \
 / /|  / / / / /_/ /  / /___/ /_/ / |/ /  __/  / /  / / /_/ / /_/ /
/_/ |_/ /_/  \____/  /_____/\____/|___/\___/  /_/  /_/\__,_/ .___/
                                                          /_/
)";
    cout << paint(logo, PINK + BOLD) << endl;
}

void printDivider()
{
    cout << paint(repeatSymbol("━", LINE_WIDTH), PINK) << endl;
}

void printThinDivider()
{
    cout << paint(repeatSymbol("─", LINE_WIDTH), GRAY) << endl;
}

void printHeader(const string& title)
{
    printDivider();
    cout << "  " << paint("♥ " + title, PINK + BOLD) << endl;
    printDivider();
}

void printSection(const string& title)
{
    cout << endl;
    cout << paint("◆ " + title, CYAN + BOLD) << endl;
}

string pinkText(const string& text)
{
    return paint(text, PINK + BOLD);
}

string yellowText(const string& text)
{
    return paint(text, YELLOW + BOLD);
}

string grayText(const string& text)
{
    return paint(text, GRAY);
}

void printText(const string& text)
{
    cout << text << endl;
}

void printBox(const string& label, const string& text)
{
    cout << paint("┌ ", GRAY) << paint(label, BOLD) << endl;
    // 依照換行符號把文字切成很多行，每行前面加上「│ 」
    size_t start = 0;
    size_t end = text.find('\n');
    while(end != string::npos)
    {
        cout << paint("│ ", GRAY) << text.substr(start, end - start) << endl;
        start = end + 1;
        end = text.find('\n', start);
    }
    cout << paint("│ ", GRAY) << text.substr(start) << endl;
    cout << paint("└" + repeatSymbol("─", LINE_WIDTH - 1), GRAY) << endl;
}

void printOption(int number, const string& text)
{
    cout << "  " << paint("[" + to_string(number) + "]", YELLOW + BOLD) << " " << text << endl;
}

void printBar(const string& label, int value, int max)
{
    // 若 max 不合理，則避免除以 0
    int filled = 0;
    if(max > 0)
        filled = value * BAR_LENGTH / max;
    if(filled < 0)
        filled = 0;
    if(filled > BAR_LENGTH)
        filled = BAR_LENGTH;

    // 有顏色時：粉紅愛心是已累積、灰色愛心是還沒累積；沒有顏色時用 ♥ 和 ♡ 區分
    string empty = USE_COLOR ? "♥" : "♡";
    cout << label << "  " << paint(repeatSymbol("♥", filled), PINK)
         << paint(repeatSymbol(empty, BAR_LENGTH - filled), GRAY)
         << "  " << value << " / " << max << endl;
}

string readLine(const string& prompt) noexcept(false)
{
    cout << paint("▶ ", PINK) << prompt;
    string line;
    // 若已經讀不到輸入（例如用測試檔餵輸入時檔案讀完了），則丟出例外結束遊戲，避免無窮迴圈
    if(!getline(cin, line))
        throw runtime_error("輸入已結束，遊戲中止");
    return trim(line);
}

void waitEnter() noexcept(false)
{
    cout << endl;
    readLine(paint("按 Enter 繼續", GRAY));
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
            cout << paint("  請輸入 " + to_string(min) + " 到 " + to_string(max) + " 之間的數字。", YELLOW) << endl;
        }
    }
}
