#include <iostream>
#include <stdexcept>
#include "Event.h"
#include "ConsoleUI.h"
using namespace std;

// =====================================================================
// Event（父類別）
// =====================================================================

Event::Event(const DataRecord& record)
    : id(record.getInt("id")),
      leadId(record.getInt("lead")),
      locationId(record.getInt("location")),
      title(record.getText("title")),
      intro(record.getText("intro")),
      dialogue(record.getText("dialogue")),
      goodResult(record.getText("good")),
      badResult(record.getText("bad")),
      rewardItemId(record.getInt("reward")),
      state(LOCKED),
      score(0),
      itemFlag(false)
{
}

Event::~Event()
{
}

int Event::getId() const
{
    return this->id;
}

int Event::getLeadId() const
{
    return this->leadId;
}

int Event::getLocationId() const
{
    return this->locationId;
}

string Event::getTitle() const
{
    return this->title;
}

int Event::getRewardItemId() const
{
    return this->rewardItemId;
}

bool Event::getItemFlag() const
{
    return this->itemFlag;
}

EventState Event::getState() const
{
    return this->state;
}

void Event::setState(EventState s)
{
    this->state = s;
}

string Event::getStateText() const
{
    if(this->state == COMPLETED)
        return "已通關";
    if(this->state == AVAILABLE)
        return "可";
    return "未開放";
}

void Event::showResult() const
{
    cout << endl;
    // 若分數不是負的，則顯示好的結果；否則顯示不好的結果
    if(this->score >= 0)
        printBox("結果", this->goodResult);
    else
        printBox("結果", this->badResult);
}

// =====================================================================
// ChoiceEvent（子類別）
// =====================================================================

ChoiceEvent::ChoiceEvent(const DataRecord& record) noexcept(false) : Event(record), optionCount(0)
{
    // 依序讀 option1、option2、option3；有寫的才算一個選項
    for(int i = 1; i <= MAX_OPTIONS; i++)
    {
        string number = to_string(i);
        if(record.hasKey("option" + number))
        {
            this->optionText[this->optionCount] = record.getText("option" + number);
            this->optionScore[this->optionCount] = record.getInt("score" + number);
            this->optionItem[this->optionCount] = (record.getInt("item" + number) == 1);
            this->optionCount++;
        }
    }
    // 若一個選項都沒有，則這個事件無法進行，丟出例外提醒填資料的人
    if(this->optionCount == 0)
        throw logic_error(record.where("option1") + " 至少要有一個選項");
}

int ChoiceEvent::play() noexcept(false)
{
    // a. 內建：分數 0、布林值 = 0
    this->score = 0;
    this->itemFlag = false;

    // b. 文本介紹、c. 對話
    printSection("事件｜" + this->title);
    printText(this->intro);
    cout << endl;
    printBox("對話", this->dialogue);

    // d. 選擇
    cout << endl;
    for(int i = 0; i < this->optionCount; i++)
        printOption(i + 1, this->optionText[i]);
    cout << endl;
    int choice = readNumber("你的選擇：", 1, this->optionCount);

    // 按了某個選項：分數 +-；若這個選項會給道具，則把布林值設為 true
    this->score = this->score + this->optionScore[choice - 1];
    if(this->optionItem[choice - 1])
        this->itemFlag = true;

    // e. 分數 -> 文本（好感度的換算交給 Game）
    this->showResult();
    return this->score;
}

// =====================================================================
// 【給沈的擴充說明】
//
// 1. 多輪選擇（初步架構 4.d「類似迴圈」）
//    目前 ChoiceEvent 只選一次。可以讓 events.txt 支援 round2_dialogue、
//    round2_option1… 這類欄位，在 play() 裡用迴圈跑很多輪，每輪的分數累加到 score。
//
// 2. 輸入關鍵字的事件（初步架構 4.d.ii「有輸入什麼詞彙」）
//    建議新增子類別，不要改 ChoiceEvent：
//
//        class KeywordEvent : public Event
//        {
//        private:
//            std::string keyword;      // 正確答案
//            int rightScore;
//            int wrongScore;
//        public:
//            KeywordEvent(const DataRecord& record);
//            int play();               // 用 readLine() 讀玩家輸入，和 keyword 比較
//        };
//
//    然後在 Game::createEvent() 加一個 type=keyword 的判斷，
//    events.txt 那筆事件寫 type=keyword 就會用新的類別。
//
// 3. 觸發條件（企劃：好感度門檻、持有道具才能觸發）
//    可以在 Event 加 requiredAffection、requiredItemId 欄位，
//    再寫一個 bool canStart(int affection, bool hasItem) const，
//    並在 Game::showMainMenu() 選地點時呼叫。
//
// 4. 每個選項自己的回應文字
//    可以加 reply1、reply2、reply3 欄位，選完先顯示該選項的回應，再顯示 good/bad。
// =====================================================================
