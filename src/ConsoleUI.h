#ifndef CONSOLEUI_H
#define CONSOLEUI_H

#include <string>
#include <vector>

// =====================================================================
// 畫面輸出與鍵盤輸入的共用小工具
//
// 所有畫面都透過這些函式輸出／讀取。想調整外觀（配色主題、寬度、
// 清空畫面）只要改 ConsoleUI.cpp 最上方的常數，Game、Event 等類別不用動。
//
// 畫面範例：
//   ────────────────────────────────────────
//     ♥ 主界面｜玩家 A
//   ────────────────────────────────────────
//
//   ◆ 事件清單
//     NEW 1. 標題
//   ┌ 對話
//   │ 第一行（太長會自動換行）
//   └───────────────────────────────────────
//     好感度     30 / 100   ♥ ██████░░░░░░░░░░░░░░
// =====================================================================

// 程式一開始呼叫一次：Windows 改用 UTF-8 並開啟顏色；鋪上整個畫面的底色
// 若目前的資料夾找不到 data/，則切換到執行檔所在的資料夾（programPath 是 main 的 argv[0]）
void moveToProgramFolder(const std::string& programPath);

void initConsole();

// 程式結束前呼叫：把終端機的顏色恢復成原本的樣子；clear 為 true 時順便清空畫面
void restoreConsole(bool clear);

// 清空整個畫面並鋪上底色（Mac、Linux、Windows 都可以用）
void clearScreen();

// 遊戲開頭的大標題圖案
void printLogo();

// 一條和畫面同寬的分隔線
void printDivider();

// 每一頁最上面的標題列（上下各一條線）
void printHeader(const std::string& title);

// 頁面中的小節標題，例如「◆ 地圖」
void printSection(const std::string& title);

// 印出一行空白行（底色會塗滿整行；請用它代替 cout << endl）
void printBlankLine();

// 印出一段文字；超過畫面寬度會自動換行
void printText(const std::string& text);

// 用框框把一段文字框起來，label 是框框左上角的小標題
void printBox(const std::string& label, const std::string& text);

// 印出一個選項，例如「  [1] 選項文字」
void printOption(int number, const std::string& text);

// 印出清單中的一項，marker 是前面的符號（例如 NEW、◎），太長換行時會對齊文字開頭
void printItem(const std::string& marker, const std::string& text);

// 印出一行「欄位名稱＋內容」，例如「  熟悉度    30」，內容會上下對齊
void printField(const std::string& label, const std::string& value);

// 回傳好感度文字，分成兩欄：數值「 30 / 100」和進度條「♥ ██████░░░░░░░░░░░░░░」
std::string heartBar(int value, int max);

// 兩欄排版：beginTwoColumns() 之後印的元件放左欄，nextColumn() 之後放右欄，
// endTwoColumns() 時左右並排畫出。畫面不夠寬時自動改成一欄（左欄內容在上、右欄在下）
void beginTwoColumns();
void nextColumn();
void endTwoColumns();

// 把文字換成主題中的「強調色／提示色／淡色」（關閉顏色時回傳原本的文字）
std::string accentText(const std::string& text);
std::string highlightText(const std::string& text);
std::string mutedText(const std::string& text);

// 顯示提示並讀入一整行（可以有空白）；輸入結束（例如測試檔讀完）時丟出例外
std::string readLine(const std::string& prompt) noexcept(false);

// 顯示「按 Enter 繼續」，按下後清空畫面，準備顯示下一頁
void waitEnter() noexcept(false);

// 讀入 min 到 max 之間的整數；輸入不合法就重新詢問，直到正確為止
int readNumber(const std::string& prompt, int min, int max) noexcept(false);

// 程式中止前呼叫：Windows 雙擊執行時，等玩家按 Enter 才關閉視窗（Mac 不需要，什麼都不做）
void waitBeforeExit();

// ---------- 彩色像素地圖 ----------

// 像素圖用的顏色控制碼（r、g、b 是 0~255）；background 為 true 是背景色，false 是文字顏色。
// 終端機不支援真彩色時自動換成最接近的 256 色；關閉顏色時回傳空字串
std::string rgbColor(int r, int g, int b, bool background);

// 印出地圖：picture 是彩色像素地圖的每一行（第一行的寬度就是地圖寬度），
// fallback 是「文字版地圖」每個選項的文字（編號從 1 開始）。
// 終端機能顯示顏色、是真的終端機視窗而且夠寬時畫彩色地圖；否則畫文字版（例如舊版 Windows、視窗太窄）
void printMap(const std::vector<std::string>& picture, const std::vector<std::string>& fallback);

// 玩家在地圖畫面的操作：number 是按下的數字鍵（1、2、3…）；
// 點擊地圖時 number 是 0，column、row 是點到地圖的第幾欄、第幾行（從 0 開始）
struct MapInput
{
    int number;
    int column;
    int row;
};

// 等玩家點擊地圖或按數字鍵 1~maxNumber（不用按 Enter）。
// 若不是真的終端機、不能顯示顏色，或數字超過 9，則改成一般的「輸入編號再按 Enter」
MapInput readMapInput(const std::string& prompt, int maxNumber) noexcept(false);

// ---------- 即時操作的畫面（結局前的走路畫面） ----------
// 平常的畫面是「印出來 → 等玩家輸入一行」；走路畫面要「按住方向鍵就一直動」，
// 所以改成：每次有按鍵就把整個畫面重畫一次（不記進頁面紀錄、不用按 Enter）

// 能不能用即時操作的畫面：要是真的終端機視窗、而且能顯示顏色（用檔案餵輸入測試時不行）
bool canUseLiveScreen();

// 終端機視窗目前有幾欄、幾行
void getScreenSize(int& columns, int& rows);

// 開始／結束即時操作：開始後按一個鍵就讀一個鍵、滑鼠點擊會回報、游標隱藏；結束時一定要恢復
void beginLiveScreen();
void endLiveScreen();

// 從畫面最上面開始，把 lines 一行一行畫出來（每行前面空兩格、用底色塗滿整行），下面多的舊內容清掉
void drawLiveScreen(const std::vector<std::string>& lines);

// 即時操作讀到的輸入
enum LiveKey
{
    LIVE_NONE,     // 時間到了，沒有按鍵
    LIVE_LEFT,     // ← 或 A
    LIVE_RIGHT,    // → 或 D
    LIVE_ENTER,    // Enter 或空白鍵
    LIVE_CLICK,    // 滑鼠左鍵按下：column、row 是點到畫面的第幾欄、第幾行（從 0 開始，和 drawLiveScreen 的行對應）
    LIVE_OTHER     // 其他按鍵
};
struct LiveInput
{
    LiveKey key;
    int column;
    int row;
};

// 最多等 waitMilliseconds 毫秒，讀一個輸入；時間到還沒有輸入時 key 是 LIVE_NONE。輸入結束時丟出例外
LiveInput readLiveInput(int waitMilliseconds) noexcept(false);

// 暫停 milliseconds 毫秒（播放動畫用）
void pauseScreen(int milliseconds);

// 計算一段文字在終端機上佔幾格（中文全形字佔 2 格，顏色控制碼不佔格）
int displayWidth(const std::string& text);

// 把一段文字依照寬度切成很多行（遇到 \n 也會換行）
std::vector<std::string> wrapText(const std::string& text, int width);

#endif
