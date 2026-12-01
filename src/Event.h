#ifndef EVENT_H
#define EVENT_H

#include <string>
#include "Config.h"
#include "DataLoader.h"

// =====================================================================
// Event：在某個地點發生的劇情事件（負責人：沈）
// 資料來源：data/events.txt
//
// 對應初步架構第 4 步「地點 -> 事件 -> 主界面」：
//   a. 內建：分數 0、布林值 = 0            → play() 一開始把 score、itemFlag 歸零
//   b. 文本介紹                             → intro
//   c. 對話                                 → dialogue
//   d. 選擇 2~3 個，按了某個選項分數 +-     → ChoiceEvent::play()
//   e. 分數 -> 好感度 -> 文本               → play() 回傳分數，由 Game 換算成好感度
//   f. 布林值 -> 道具 -> 文本               → itemFlag，由 Game 發道具
//
// 設計：Event 是抽象父類別，放所有事件共用的資料；
//       「怎麼玩這個事件」寫在子類別的 play()（多型）。
//       Game 只用 Event* 呼叫 play()，不需要知道是哪一種事件。
//
// 目前只有一種子類別 ChoiceEvent（選選項）。擴充方式見 Event.cpp 最下方與
// docs/分工與填寫說明.md。
// =====================================================================

// 事件狀態：對應主界面清單的（未開放）（可）（已通關）
enum EventState
{
    LOCKED,      // 未開放
    AVAILABLE,   // 可
    COMPLETED    // 已通關
};

class Event
{
protected:
    int id;
    int leadId;              // 屬於哪位男主角的路線
    int locationId;          // 在哪個地點發生
    std::string title;
    std::string intro;       // 文本介紹
    std::string dialogue;    // 對話
    std::string goodResult;  // 分數 >= 0 時顯示的結果文字
    std::string badResult;   // 分數 < 0 時顯示的結果文字
    int rewardItemId;        // 觸發 itemFlag 時獲得的道具代號，0 表示沒有道具

    EventState state;
    int score;               // 這次遊玩累積的分數
    bool itemFlag;           // 這次遊玩是否觸發「獲得道具」

    // 依照分數顯示結果文字（子類別的 play() 最後呼叫）
    void showResult() const;

public:
    // 從 events.txt 的一筆資料讀取共用欄位
    Event(const DataRecord& record);
    virtual ~Event();

    int getId() const;
    int getLeadId() const;
    int getLocationId() const;
    std::string getTitle() const;
    int getRewardItemId() const;
    bool getItemFlag() const;

    EventState getState() const;
    void setState(EventState s);
    // 回傳「未開放」「可」「已通關」
    std::string getStateText() const;

    // 進行這個事件，回傳這次得到的分數；每種事件自己決定怎麼玩
    virtual int play() noexcept(false) = 0;
};

// ---------------------------------------------------------------------
// ChoiceEvent：最基本的事件，顯示對話後讓玩家從 2~3 個選項中選一個
// ---------------------------------------------------------------------
class ChoiceEvent : public Event
{
private:
    int optionCount;
    std::string optionText[MAX_OPTIONS];
    int optionScore[MAX_OPTIONS];    // 選了這個選項分數加減多少
    bool optionItem[MAX_OPTIONS];    // 選了這個選項是否獲得道具

public:
    ChoiceEvent(const DataRecord& record) noexcept(false);

    // 覆寫 Event::play()
    int play() noexcept(false);
};

#endif
