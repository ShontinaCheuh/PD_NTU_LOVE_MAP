// =====================================================================
// 台大心動座標：NTU Love Map
// 程式進入點：只負責建立 Game、開始遊戲，並統一處理所有例外
// =====================================================================
#include <iostream>
#include <stdexcept>
#include "Game.h"
#include "ConsoleUI.h"
using namespace std;

int main()
{
    initConsole();   // Windows 終端機改用 UTF-8，中文才不會變亂碼

    try
    {
        Game game;     // 建立時會讀取 data/ 中的所有資料
        game.run();
    }
    // 讀檔失敗、資料格式錯誤等問題都會丟到這裡，顯示原因後結束，而不是直接當掉
    catch(const exception& e)
    {
        cout << endl << "【程式中止】" << e.what() << endl;
        return 1;
    }
    return 0;
}
