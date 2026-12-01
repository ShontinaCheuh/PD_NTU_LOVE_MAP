#include <iostream>
#include <stdexcept>
#include "ConsoleUI.h"
#include "DataLoader.h"
using namespace std;

void printDivider()
{
    cout << "＝＝＝＝＝＝＝＝＝＝＝＝＝＝＝＝＝＝＝＝" << endl;
}

void printTitle(const string& title)
{
    cout << endl;
    cout << "＝＝＝＝＝ " << title << " ＝＝＝＝＝" << endl;
}

void printText(const string& text)
{
    cout << text << endl;
}

string readLine(const string& prompt) noexcept(false)
{
    cout << prompt;
    string line;
    // 若已經讀不到輸入（例如用測試檔餵輸入時檔案讀完了），則丟出例外結束遊戲，避免無窮迴圈
    if(!getline(cin, line))
        throw runtime_error("輸入已結束，遊戲中止");
    return trim(line);
}

void waitEnter() noexcept(false)
{
    readLine("（按 Enter 進入下一頁）");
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
            cout << "請輸入 " << min << " 到 " << max << " 之間的數字。" << endl;
        }
    }
}
