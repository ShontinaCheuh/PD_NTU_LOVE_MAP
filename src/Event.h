#ifndef EVENT_H
#define EVENT_H

#include <string>
#include "Config.h"
#include "DataLoader.h"

// =====================================================================
// Event：在某個地點發生的劇情事件（負責人：沈）
// 資料來源：data/events.txt
//
// 一個事件由「開場介紹」加上 1~MAX_SCENES 段「對話」組成：
//   - 有選項的對話：顯示對話 → 玩家從 2~4 個選項中選一個 → 分數 +-、熟悉度 +-
//   - 沒有選項的對話：顯示對話 → 按 Enter 繼續
//   每段對話一頁，所有選項的分數加總就是這次事件的分數（換算成好感度），
//   所有選項的熟悉度加總就是這次事件增加的熟悉度。
//
// 對應初步架構第 4 步「地點 -> 事件 -> 主界面」：
//   a. 內建：分數 0、布林值 = 0            → play() 一開始把 score、itemFlag 歸零
//   b. 文本介紹                             → intro
//   c. 對話                                 → 每一段 Scene 的 text
//   d. 選擇 2~3 個（類似迴圈）              → ChoiceEvent::play() 一段一段跑
//   e. 分數 -> 好感度 -> 文本               → play() 回傳總分，由 Game 換算成好感度
//   f. 布林值 -> 道具 -> 文本               → itemFlag，由 Game 發道具
//
// 設計：Event 是抽象父類別，放所有事件共用的資料；
//       「怎麼玩這個事件」寫在子類別的 play()（多型）。
//       Game 只用 Event* 呼叫 play()，不需要知道是哪一種事件。
// =====================================================================

// 事件狀態：對應主界面清單的（未開放）（可）（已通關）
enum EventState
{
    LOCKED,      // 未開放
    AVAILABLE,   // 可
    COMPLETED    // 已通關
};

// 一段對話：一段文字，加上 0~MAX_OPTIONS 個選項（0 個表示只有對話、按 Enter 繼續）
struct Scene
{
    std::string text;
    int optionCount;
    std::string optionText[MAX_OPTIONS];
    std::string optionReply[MAX_OPTIONS];
    int optionScore[MAX_OPTIONS];    // 選了這個選項分數加減多少
    int optionFamiliarity[MAX_OPTIONS]; // 選了這個選項熟悉度加減多少
    bool optionItem[MAX_OPTIONS];    // 選了這個選項是否獲得道具
};

class Event
{
protected:
    int id;
    int leadId;              // 屬於哪位男主角的路線
    int locationId;          // 在哪個地點發生
    int requiredAffection;
    int requiredItemId;
    std::string title;
    std::string intro;       // 開場介紹
    std::string goodResult;  // 總分 >= 0 時顯示的結果文字
    std::string badResult;   // 總分 < 0 時顯示的結果文字
    int rewardItemId;        // 觸發 itemFlag 時獲得的道具代號，0 表示沒有道具

    EventState state;
    int score;               // 這次遊玩累積的分數
    bool itemFlag;           // 這次遊玩是否觸發「獲得道具」
    int familiarityScore;    // 這次遊玩累積的熟悉度

    // 依照總分顯示結果文字（子類別的 play() 最後呼叫）
    void showResult(const std::string& playerName) const;

public:
    // 從 events.txt 的一筆資料讀取共用欄位
    Event(const DataRecord& record);
    virtual ~Event();

    int getId() const;
    int getLeadId() const;
    int getLocationId() const;
    std::string getTitle() const;
    int getRewardItemId() const;
    int getRequiredItemId() const;
    bool getItemFlag() const;
    // 這次遊玩累積的熟悉度（play() 之後由 Game 加到熟悉度）
    int getFamiliarityScore() const;
    bool canStart(int affection, bool hasItem)const;

    EventState getState() const;
    void setState(EventState s);
    // 回傳「未開放」「可」「已通關」
    std::string getStateText() const;

    // 進行這個事件，回傳這次得到的總分；每種事件自己決定怎麼玩
    virtual int play(const std::string& playerName) noexcept(false) = 0;
};

// ---------------------------------------------------------------------
// ChoiceEvent：最基本的事件，一段一段顯示對話，有選項的段落讓玩家選擇
// ---------------------------------------------------------------------
class ChoiceEvent : public Event
{
private:
    int sceneCount;
    Scene scenes[MAX_SCENES];

    // 從資料中讀取第 number 段對話（dialogueN、choiceN_1、scoreN_1、itemN_1…）
    Scene readScene(const DataRecord& record, int number) const noexcept(false);

    // 進行一段對話，回傳這段得到的分數
    int playScene(int index, const std::string& playerName) noexcept(false);

public:
    ChoiceEvent(const DataRecord& record) noexcept(false);

    // 覆寫 Event::play()
    int play(const std::string& playerName) noexcept(false);
};

class KeywordEvent : public Event
{
private:
    std::string prompt;       // 提示問題或對話文字
    std::string keyword;      // 正確關鍵字
    int rightScore;           // 答對加幾分
    int wrongScore;           // 答錯扣幾分（或加幾分）
    bool rewardOnRight;       // 答對是否觸發獲得道具

public:
    KeywordEvent(const DataRecord& record) noexcept(false);

    // 覆寫 Event::play()
    int play(const std::string& playerName) noexcept(false);
};

#endif
