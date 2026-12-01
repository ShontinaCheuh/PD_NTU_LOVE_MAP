#ifndef CONSOLEUI_H
#define CONSOLEUI_H

#include <string>

// =====================================================================
// 畫面輸出與鍵盤輸入的共用小工具
// 所有畫面都透過這些函式輸出／讀取，之後想統一改外觀（分隔線、顏色、
// 逐字顯示效果…）只要改 ConsoleUI.cpp 一個地方。
// =====================================================================

// 印一條分隔線
void printDivider();

// 印出帶有分隔線的標題，例如「＝＝＝＝＝ 標題 ＝＝＝＝＝」
void printTitle(const std::string& title);

// 印出一段文字
void printText(const std::string& text);

// 顯示提示並讀入一整行（可以有空白）；輸入結束（例如測試檔讀完）時丟出例外
std::string readLine(const std::string& prompt) noexcept(false);

// 顯示「按 Enter 進入下一頁」並等待
void waitEnter() noexcept(false);

// 讀入 min 到 max 之間的整數；輸入不合法就重新詢問，直到正確為止
int readNumber(const std::string& prompt, int min, int max) noexcept(false);

#endif
