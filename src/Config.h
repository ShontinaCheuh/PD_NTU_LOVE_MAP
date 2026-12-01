#ifndef CONFIG_H
#define CONFIG_H

#include <string>

// =====================================================================
// 遊戲規則常數
// 想調整數值時只要改這裡，其他程式會自動跟著變，不需要到處找數字。
// （劇情相關的數字，例如選項分數、HE 門檻，放在 data/ 的文字檔裡）
// =====================================================================

// 每個事件最多幾段對話（一個地點的事件大約有 3~5 段對話）
const int MAX_SCENES = 5;

// 每段對話最多幾個選項（初步架構：選擇 2~3 個）
const int MAX_OPTIONS = 3;

// 好感度的下限與上限
const int AFFECTION_MIN = 0;
const int AFFECTION_MAX = 100;

// 每完成一個事件，熟悉度增加多少（暫定規則，組內確定後再改）
const int FAMILIARITY_PER_EVENT = 10;

// 資料檔所在的資料夾（程式要在專案最外層資料夾執行）
const std::string DATA_FOLDER = "data/";

// 資料檔裡還沒寫內容時使用的字，程式看到它就會顯示【待填入：…】
const std::string PLACEHOLDER = "待填入";

#endif
