#include <iostream>
#include <stdexcept>
#include "Event.h"
#include "ConsoleUI.h"
using namespace std;

// 將劇情文字中的 {playerName} 替換成玩家實際輸入的姓名
string replacePlayerName(string text, const string& playerName)
{
    const string key = "{playerName}";
    size_t pos = 0;

    while((pos = text.find(key, pos)) != string::npos)
    {
        text.replace(pos, key.length(), playerName);
        pos += playerName.length();
    }

    return text;
}

// =====================================================================
// Event（父類別）
// =====================================================================

Event::Event(const DataRecord& record)
    : id(record.getInt("id")),
      leadId(record.getInt("lead")),
      locationId(record.getInt("location")),
      title(record.getText("title")),
      intro(record.getText("intro")),
      goodResult(record.getText("good")),
      badResult(record.getText("bad")),
      rewardItemId(record.getInt("reward")),
      requiredAffection(record.hasKey("reqAffection") ? record.getInt("reqAffection") : 0),
      requiredItemId(record.hasKey("reqItem") ? record.getInt("reqItem") : 0),
      state(LOCKED),
      score(0),
      itemFlag(false),
      familiarityScore(0)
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

int Event::getFamiliarityScore() const
{
    return this->familiarityScore;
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

int Event::getRequiredItemId() const
{
    return this->requiredItemId;
}

bool Event::ownsItem(int itemId) const
{
    for(int i = 0; i < static_cast<int>(this->ownedItems.size()); i++)
    {
        if(this->ownedItems[i] == itemId)
            return true;
    }
    return false;
}

void Event::gainItem(int itemId)
{
    if(this->ownsItem(itemId))
        return;
    this->ownedItems.push_back(itemId);
    this->gainedItems.push_back(itemId);
}

void Event::setOwnedItems(const vector<int>& itemIds)
{
    this->ownedItems = itemIds;
}

vector<int> Event::getGainedItems() const
{
    return this->gainedItems;
}

vector<int> Event::getUsedItemIds() const
{
    // 一般的事件沒有用到 giveN_i、needN、lackN
    return vector<int>();
}

// 把「4,5,6」這種用逗號分開的道具代號，拆成整數放進 list；有不是整數的就丟出例外
static void readItemList(const DataRecord& record, const string& key, vector<int>& list) noexcept(false)
{
    if(!record.hasKey(key))
        return;
    string text = record.getValue(key);
    string part = "";
    for(int i = 0; i <= static_cast<int>(text.length()); i++)
    {
        if(i == static_cast<int>(text.length()) || text[i] == ',')
        {
            part = trim(part);
            if(part == "" || part.find_first_not_of("0123456789") != string::npos)
                throw logic_error(record.where(key) + " 要寫道具代號，多個用逗號分開，例如 4,5");
            list.push_back(stoi(part));
            part = "";
        }
        else
            part += text[i];
    }
}

bool Event::canStart(int affection, bool hasItem) const
{
    if(affection < this->requiredAffection)
        return false;
    if(this->requiredItemId != 0 && !hasItem)
        return false;
    return true;
}

void Event::showResult(const string& playerName) const
{
    printBlankLine();

    if(this->score >= 0)
        printBox("結果", replacePlayerName(this->goodResult, playerName));
    else
        printBox("結果", replacePlayerName(this->badResult, playerName));
}

// =====================================================================
// ChoiceEvent（子類別）
// =====================================================================

ChoiceEvent::ChoiceEvent(const DataRecord& record) noexcept(false) : Event(record), sceneCount(0)
{
    // 依序讀 dialogue1、dialogue2……，有寫的才算一段對話
    for(int number = 1; number <= MAX_SCENES; number++)
    {
        if(!record.hasKey("dialogue" + to_string(number)))
            continue;
        // 若中間跳號（例如有 dialogue3 卻沒有 dialogue2），則提醒填資料的人
        if(this->sceneCount != number - 1)
            throw logic_error(record.where("dialogue" + to_string(this->sceneCount + 1))
                              + " 缺少：對話要從 1 開始連續編號");
        this->scenes[this->sceneCount] = this->readScene(record, number);
        this->sceneCount++;
    }
    // 若一段對話都沒有，則這個事件無法進行
    if(this->sceneCount == 0)
        throw logic_error(record.where("dialogue1") + " 至少要有一段對話");
}

Scene ChoiceEvent::readScene(const DataRecord& record, int number) const noexcept(false)
{
    Scene scene;
    string n = to_string(number);
    scene.text = record.getText("dialogue" + n);
    scene.optionCount = 0;
    readItemList(record, "need" + n, scene.needItems);
    readItemList(record, "lack" + n, scene.lackItems);

    // 依序讀 choiceN_1、choiceN_2、choiceN_3；有寫的才算一個選項
    for(int i = 1; i <= MAX_OPTIONS; i++)
    {
        string key = n + "_" + to_string(i);
        if(record.hasKey("choice" + key))
        {
            scene.optionText[scene.optionCount] = record.getText("choice" + key);
            scene.optionScore[scene.optionCount] = record.getInt("score" + key);
            scene.optionItem[scene.optionCount] = (record.getInt("item" + key) == 1);

            // 直接給道具可以不寫，不寫就是 0（沒有）
            if(record.hasKey("give" + key))
                scene.optionGive[scene.optionCount] = record.getInt("give" + key);
            else
                scene.optionGive[scene.optionCount] = 0;

            // 熟悉度可以不寫，不寫就是 0
            if(record.hasKey("fam" + key))
                scene.optionFamiliarity[scene.optionCount] = record.getInt("fam" + key);
            else
                scene.optionFamiliarity[scene.optionCount] = 0;

            if(record.hasKey("reply" + key))
                scene.optionReply[scene.optionCount] = record.getText("reply" + key);
            else
                scene.optionReply[scene.optionCount] = "";

            scene.optionCount++;
        }
    }
    return scene;
}

bool ChoiceEvent::isSceneShown(const Scene& scene) const
{
    for(int i = 0; i < static_cast<int>(scene.needItems.size()); i++)
    {
        if(!this->ownsItem(scene.needItems[i]))
            return false;
    }
    for(int i = 0; i < static_cast<int>(scene.lackItems.size()); i++)
    {
        if(this->ownsItem(scene.lackItems[i]))
            return false;
    }
    return true;
}

int ChoiceEvent::countShownScenes(int from) const
{
    int count = 0;
    for(int i = from; i < this->sceneCount; i++)
    {
        if(this->isSceneShown(this->scenes[i]))
            count++;
    }
    return count;
}

vector<int> ChoiceEvent::getUsedItemIds() const
{
    vector<int> ids;
    for(int i = 0; i < this->sceneCount; i++)
    {
        const Scene& scene = this->scenes[i];
        for(int j = 0; j < static_cast<int>(scene.needItems.size()); j++)
            ids.push_back(scene.needItems[j]);
        for(int j = 0; j < static_cast<int>(scene.lackItems.size()); j++)
            ids.push_back(scene.lackItems[j]);
        for(int j = 0; j < scene.optionCount; j++)
        {
            if(scene.optionGive[j] != 0)
                ids.push_back(scene.optionGive[j]);
        }
    }
    return ids;
}

int ChoiceEvent::playScene(int index, int number, int total, const string& playerName) noexcept(false)
{
    const Scene& scene = this->scenes[index];

    // c. 對話
    printBlankLine();
    printBox("對話 " + to_string(number) + "/" + to_string(total),
         replacePlayerName(scene.text, playerName));

    // 若這段沒有選項，則只是對話，分數不變
    if(scene.optionCount == 0)
        return 0;

    // d. 選擇
    printBlankLine();
    for(int i = 0; i < scene.optionCount; i++)
        printOption(i + 1, replacePlayerName(scene.optionText[i], playerName));
    printBlankLine();
    int choice = readNumber("你的選擇：", 1, scene.optionCount);

    // 如果這個選項有設定回應文字，就先印出來
    if(scene.optionReply[choice - 1] != "")
    {
        printBlankLine();
        printBox("回應", replacePlayerName(scene.optionReply[choice - 1], playerName));
    }

    // 若這個選項會給道具，則把布林值設為 true
    if(scene.optionItem[choice - 1])
        this->itemFlag = true;
    // 若這個選項直接給道具，則記下來（Game 在事件結束後發給玩家）
    if(scene.optionGive[choice - 1] != 0)
        this->gainItem(scene.optionGive[choice - 1]);
    // 熟悉度直接累加；分數則回傳給 play() 加總
    this->familiarityScore = this->familiarityScore + scene.optionFamiliarity[choice - 1];
    return scene.optionScore[choice - 1];
}

int ChoiceEvent::play(const string& playerName) noexcept(false)
{
    // a. 內建：分數 0、布林值 = 0
    this->score = 0;
    this->itemFlag = false;
    this->familiarityScore = 0;
    this->gainedItems.clear();

    // b. 文本介紹
    printSection("事件｜" + this->title);
    printText(replacePlayerName(this->intro, playerName));

    // c、d. 一段一段進行對話（類似迴圈），每段的分數加起來；道具條件不成立的段落跳過
    int number = 0;
    for(int i = 0; i < this->sceneCount; i++)
    {
        if(!this->isSceneShown(this->scenes[i]))
            continue;
        number++;
        // 已經演完的段數 + 從這段開始還會出現的段數 = 總段數（選項給的道具可能改變後面的段落）
        int total = number - 1 + this->countShownScenes(i);
        this->score = this->score + this->playScene(i, number, total, playerName);
        // 若後面還有對話，則按 Enter 換到下一頁
        if(this->countShownScenes(i + 1) > 0)
        {
            waitEnter();
            printSection("事件｜" + this->title);
        }
    }

    // e. 總分 -> 文本（好感度的換算交給 Game）
    this->showResult(playerName);
    return this->score;
}

KeywordEvent::KeywordEvent(const DataRecord& record) noexcept(false)
    : Event(record),
      prompt(record.getText("dialogue1")),
      keyword(record.getText("keyword")),
      rightScore(record.getInt("rightScore")),
      wrongScore(record.getInt("wrongScore")),
      rewardOnRight(record.hasKey("rewardOnRight") ? (record.getInt("rewardOnRight") == 1) : false)
{
}

int KeywordEvent::play(const string& playerName) noexcept(false)
{
    // a. 內建：分數 0、布林值 = false
    this->score = 0;
    this->itemFlag = false;

    // b. 文本介紹
    printSection("事件｜" + this->title);
    printText(replacePlayerName(this->intro, playerName));

    // c. 顯示問題對話
    printBlankLine();
    printBox("對話", replacePlayerName(this->prompt, playerName));

    // d. 玩家輸入文字，檢查是否包含關鍵字
    printBlankLine();
    string answer = readLine("你的回答：");

    if(answer.find(this->keyword) != string::npos)
    {
        this->score = this->rightScore;
        if(this->rewardOnRight)
            this->itemFlag = true;
    }
    else
    {
        this->score = this->wrongScore;
    }

    // e. 總分 -> 文本
    this->showResult(playerName);
    return this->score;
}

// =====================================================================
// 【給沈的擴充說明】
//
// 1. 輸入關鍵字的事件（初步架構 4.d.ii「有輸入什麼詞彙」）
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
//    （也可以改成 Scene 裡多一種「輸入關鍵字」的對話，讓同一個事件混合使用）
//
// 2. 觸發條件（企劃：好感度門檻、持有道具才能觸發）
//    可以在 Event 加 requiredAffection、requiredItemId 欄位，
//    再寫一個 bool canStart(int affection, bool hasItem) const，
//    並在 Game::unlockNextEvent() 或 Game::showMainMenu() 選地點時呼叫。
//
// 3. 每個選項自己的回應文字
//    可以在 Scene 加 reply[MAX_OPTIONS]，events.txt 加 replyN_1 欄位，
//    在 playScene() 選完之後先顯示該選項的回應。
//
// 4. 對話數量上限
//    一個事件最多幾段對話、每段最多幾個選項，改 Config.h 的 MAX_SCENES、MAX_OPTIONS。
// =====================================================================
