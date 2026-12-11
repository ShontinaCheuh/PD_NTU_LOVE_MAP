// =====================================================================
// 台大心動座標：NTU Love Map
// 程式進入點：只負責建立 Game、開始遊戲、詢問是否再玩一次，並統一處理所有例外
// =====================================================================
#include <iostream>
#include <string>
#include <stdexcept>
#include "Game.h"
#include "ConsoleUI.h"
using namespace std;

int main(int argc, char* argv[])
{
    // 在 Finder 雙擊執行時，程式會從家目錄開始執行而找不到 data/，所以先切到執行檔所在的資料夾
    if(argc > 0)
        moveToProgramFolder(argv[0]);
    initConsole();   // Windows 終端機改用 UTF-8 並開啟顏色；鋪上遊戲底色

    try
    {
        string playerName = "";   // 第一輪還不知道名字
        bool playAgain = true;
        while(playAgain)
        {
            // 每一輪都建立新的 Game：重新讀資料，好感度、道具、事件狀態自然全部歸零，
            // 不需要另外寫「重設」的程式。上一輪的 game 離開大括號時會自動解構、釋放記憶體。
            Game game;
            game.run(playerName);
            playerName = game.getPlayerName();   // 記住名字，再玩一次時不用重新輸入

            printBlankLine();
            printOption(1, "再玩一次（可以選擇其他男主角）");
            printOption(2, "離開遊戲");
            printBlankLine();
            playAgain = (readNumber("你的選擇：", 1, 2) == 1);
            if(playAgain)
                clearScreen();
        }
        restoreConsole(true);   // 恢復終端機原本的顏色並清空畫面
        cout << "下次見！" << endl;
    }
    // 讀檔失敗、資料格式錯誤等問題都會丟到這裡，顯示原因後結束，而不是直接當掉
    catch(const exception& e)
    {
        cout << endl << "【程式中止】" << e.what() << endl;
        restoreConsole(false);  // 只恢復顏色，保留錯誤訊息
        waitBeforeExit();       // Windows 雙擊執行時，讓視窗停住，才看得到錯誤訊息
        return 1;
    }
    return 0;
}
