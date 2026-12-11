#ifndef CONFIG_H
#define CONFIG_H

#include <string>

// =====================================================================
// 遊戲規則常數
// 想調整數值時只要改這裡，其他程式會自動跟著變，不需要到處找數字。
// （劇情相關的數字，例如選項分數、HE 門檻，放在 data/ 的文字檔裡）
// =====================================================================

// 每個事件最多幾段對話（林予珩事件二含三題合音小遊戲，共 11 段）
const int MAX_SCENES = 12;

// 每段對話最多幾個選項（劇本中最多 4 個選項）
const int MAX_OPTIONS = 4;

// 好感度的下限與上限
const int AFFECTION_MIN = 0;
const int AFFECTION_MAX = 100;

// 資料檔所在的資料夾（程式要在專案最外層資料夾執行）
const std::string DATA_FOLDER = "data/";
// 結局前走路畫面的小人圖檔放在這裡（女主角固定是 girl_stand、girl_walk_a、girl_walk_b）
const std::string SPRITE_FOLDER = DATA_FOLDER + "sprites/";

// 資料檔裡還沒寫內容時使用的字，程式看到它就會顯示【待填入：…】
const std::string PLACEHOLDER = "待填入";

#endif
