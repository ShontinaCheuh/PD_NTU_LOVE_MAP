#include <iostream>
#include <stdexcept>
#include <cstdlib>   // system()
#include "ConsoleUI.h"
#include "DataLoader.h"
#ifdef _WIN32
#include <windows.h>   // 只有 Windows 才需要：設定終端機編碼
#endif
using namespace std;

// 分隔線的長度（所有線條都用這個長度，畫面才會整齊）
const int LINE_WIDTH = 36;

// 愛心條總共幾格
const int BAR_LENGTH = 10;

// 若想在除錯時保留之前的畫面，可以改成 false
const bool CLEAR_ON_ENTER = true;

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
    cout << R"(
   _  _ _____ _   _   _                     __  __
  | \| |_   _| | | | | |   _____ _____     |  \/  |__ _ _ __
  | .` | | | | |_| | | |__/ _ \ V / -_)    | |\/| / _` | '_ \
  |_|\_| |_|  \___/  |____\___/\_/\___|    |_|  |_\__,_| .__/
                                                       |_|
)" << endl;
}

void printDivider()
{
    cout << repeatSymbol("═", LINE_WIDTH) << endl;
}

void printThinDivider()
{
    cout << repeatSymbol("─", LINE_WIDTH) << endl;
}

void printHeader(const string& title)
{
    printDivider();
    cout << " ♥ " << title << endl;
    printDivider();
}

void printSection(const string& title)
{
    // 標題字數不固定，所以線條另起一行，長度才會一致
    cout << endl;
    cout << "◆ " << title << endl;
    printThinDivider();
}

void printText(const string& text)
{
    cout << text << endl;
}

void printBox(const string& label, const string& text)
{
    cout << "┌ " << label << endl;
    // 依照換行符號把文字切成很多行，每行前面加上「│ 」
    size_t start = 0;
    size_t end = text.find('\n');
    while(end != string::npos)
    {
        cout << "│ " << text.substr(start, end - start) << endl;
        start = end + 1;
        end = text.find('\n', start);
    }
    cout << "│ " << text.substr(start) << endl;
    cout << "└" << repeatSymbol("─", LINE_WIDTH - 1) << endl;
}

void printOption(int number, const string& text)
{
    cout << "  [" << number << "] " << text << endl;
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

    cout << label << "  " << repeatSymbol("♥", filled) << repeatSymbol("♡", BAR_LENGTH - filled)
         << "  " << value << " / " << max << endl;
}

string readLine(const string& prompt) noexcept(false)
{
    cout << "▶ " << prompt;
    string line;
    // 若已經讀不到輸入（例如用測試檔餵輸入時檔案讀完了），則丟出例外結束遊戲，避免無窮迴圈
    if(!getline(cin, line))
        throw runtime_error("輸入已結束，遊戲中止");
    return trim(line);
}

void waitEnter() noexcept(false)
{
    cout << endl;
    readLine("按 Enter 繼續");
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
            cout << "  請輸入 " << min << " 到 " << max << " 之間的數字。" << endl;
        }
    }
}
