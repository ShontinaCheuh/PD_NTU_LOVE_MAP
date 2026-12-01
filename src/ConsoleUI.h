#ifndef CONSOLEUI_H
#define CONSOLEUI_H

#include <string>

// =====================================================================
// 畫面輸出與鍵盤輸入的共用小工具
// 所有畫面都透過這些函式輸出／讀取，想統一改外觀（線條、符號、清空畫面）
// 只要改 ConsoleUI.cpp 一個地方，Game、Event 等類別不用動。
//
// 畫面範例：
//   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
//     ♥ 主界面
//   ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
//   ◆ 事件清單
//   ┌ 對話
//   │ 第一行
//   │ 第二行
//   └──────────────────────────
//   好感度  ♥♥♥♡♡♡♡♡♡♡  30 / 100
// =====================================================================

// 程式一開始呼叫一次：Windows 的終端機改用 UTF-8，中文和符號才不會變亂碼
void initConsole();

// 清空整個畫面（Mac、Linux、Windows 都可以用）
void clearScreen();

// 遊戲開頭的大標題圖案
void printLogo();

// 粗分隔線 ━━━━
void printDivider();

// 細分隔線 ────
void printThinDivider();

// 每一頁最上面的標題列（上下兩條粗線）
void printHeader(const std::string& title);

// 頁面中的小節標題，例如「◆ 地圖」（有顏色）
void printSection(const std::string& title);

// 把文字變成粉紅色／黃色／灰色（在 ConsoleUI.cpp 關閉顏色時，回傳原本的文字）
std::string pinkText(const std::string& text);
std::string yellowText(const std::string& text);
std::string grayText(const std::string& text);

// 直接印出一段文字（可以有很多行）
void printText(const std::string& text);

// 用框框把一段文字框起來，label 是框框左上角的小標題
void printBox(const std::string& label, const std::string& text);

// 印出一個選項，例如「  [1] 選項文字」
void printOption(int number, const std::string& text);

// 印出愛心條，例如「好感度  ♥♥♥♡♡♡♡♡♡♡  30 / 100」
void printBar(const std::string& label, int value, int max);

// 顯示提示並讀入一整行（可以有空白）；輸入結束（例如測試檔讀完）時丟出例外
std::string readLine(const std::string& prompt) noexcept(false);

// 顯示「按 Enter 繼續」，按下後清空畫面，準備顯示下一頁
void waitEnter() noexcept(false);

// 讀入 min 到 max 之間的整數；輸入不合法就重新詢問，直到正確為止
int readNumber(const std::string& prompt, int min, int max) noexcept(false);

#endif
