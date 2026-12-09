#include <iostream>
#include <fstream>
#include <stdexcept>
#include "Game.h"
#include "WalkScene.h"
#include "Config.h"
#include "ConsoleUI.h"
using namespace std;

// =====================================================================
// 建立與釋放
// =====================================================================

Game::Game() noexcept(false) : player("玩家"), leadIndex(-1), finalLocationId(-1), heThreshold(0), heFamiliarity(0),
                               heEventId(0), beEventId(0)
{
    try
    {
        this->loadIntro();
        this->loadLeads();
        this->loadLocations();
        this->loadItems();
        this->loadEvents();
        this->loadEndings();
        this->checkData();
    }
    // 若讀資料途中出錯，建構子沒有完成，~Game() 不會被呼叫，
    // 則要先自己 delete 已經 new 出來的事件，再把同一個例外丟給 main()
    catch(...)
    {
        this->deleteEvents();
        throw;
    }
}

Game::~Game()
{
    this->deleteEvents();
}

void Game::deleteEvents()
{
    for(int i = 0; i < static_cast<int>(this->events.size()); i++)
    {
        delete this->events[i];
        this->events[i] = nullptr;
    }
    this->events.clear();
    this->route.clear();
}

// =====================================================================
// 讀取資料
// =====================================================================

void Game::loadIntro() noexcept(false)
{
    vector<DataRecord> records = loadRecords("intro.txt");
    if(records.size() == 0)
        throw logic_error("intro.txt 是空的");
    this->title = records[0].getText("title");
    this->introText = records[0].getText("intro");
    this->rulesText = records[0].getText("rules");
}

void Game::loadLeads() noexcept(false)
{
    vector<DataRecord> records = loadRecords("characters.txt");
    for(int i = 0; i < static_cast<int>(records.size()); i++)
        this->leads.push_back(MaleLead(records[i]));
}

void Game::loadLocations() noexcept(false)
{
    vector<DataRecord> records = loadRecords("locations.txt");
    for(int i = 0; i < static_cast<int>(records.size()); i++)
        this->locations.push_back(Location(records[i]));
}

void Game::loadItems() noexcept(false)
{
    vector<DataRecord> records = loadRecords("items.txt");
    for(int i = 0; i < static_cast<int>(records.size()); i++)
        this->items.push_back(Item(records[i]));
}

void Game::loadEvents() noexcept(false)
{
    vector<DataRecord> records = loadRecords("events.txt");
    for(int i = 0; i < static_cast<int>(records.size()); i++)
        this->events.push_back(this->createEvent(records[i]));
}

void Game::loadEndings() noexcept(false)
{
    // 每位男主角一筆結局；要等玩家選了男主角，prepareEnding() 才取出需要的那一筆
    this->endingRecords = loadRecords("endings.txt");
    if(this->endingRecords.size() == 0)
        throw logic_error("endings.txt 是空的");
    // 先把整數欄位讀一次，若有填錯，則一開始就丟出例外，不用等玩到結局才發現
    for(int i = 0; i < static_cast<int>(this->endingRecords.size()); i++)
    {
        this->endingRecords[i].getInt("lead");
        this->endingRecords[i].getInt("location");
        this->endingRecords[i].getInt("he_threshold");
        if(this->endingRecords[i].hasKey("he_familiarity"))
            this->endingRecords[i].getInt("he_familiarity");
        this->readEndingEventId(this->endingRecords[i], "he_event");
        this->readEndingEventId(this->endingRecords[i], "be_event");
    }
}

Event* Game::createEvent(const DataRecord& record) const noexcept(false)
{
    string type = record.getValue("type");
    // 若沒寫 type 或寫 choice，則是選選項的事件
    if(type == "" || type == "choice")
        return new ChoiceEvent(record);

    // TODO(沈)：新增其他種類的事件時，在這裡加判斷，例如
    //   if(type == "keyword")
    //       return new KeywordEvent(record);

    throw logic_error(record.where("type") + " 是不認得的事件類型：" + type);
}

// data/sprites/ 裡有沒有這個小人圖檔
static bool spriteExists(const string& name)
{
    ifstream file((SPRITE_FOLDER + name + ".ppm").c_str());
    return static_cast<bool>(file);
}

void Game::checkData() const noexcept(false)
{
    if(this->leads.size() == 0)
        throw logic_error("characters.txt 至少要有一位男主角");

    // 結局前走路畫面的小人圖檔：女主角三張、每位男主角一張（遊戲一開始就檢查，不要玩到最後才發現少圖）
    const string girlImages[3] = {"girl_stand", "girl_walk_a", "girl_walk_b"};
    for(int i = 0; i < 3; i++)
    {
        if(!spriteExists(girlImages[i]))
            throw runtime_error("找不到女主角的小人圖檔 " + SPRITE_FOLDER + girlImages[i] + ".ppm");
    }
    for(int i = 0; i < static_cast<int>(this->leads.size()); i++)
    {
        if(!spriteExists(this->leads[i].getSprite()))
            throw runtime_error("characters.txt 中 " + this->leads[i].getName() + " 的 sprite="
                                + this->leads[i].getSprite() + " 找不到圖檔 " + SPRITE_FOLDER
                                + this->leads[i].getSprite() + ".ppm");
    }

    int normalCount = 0;
    int finalCount = 0;
    for(int i = 0; i < static_cast<int>(this->locations.size()); i++)
    {
        if(this->locations[i].isFinal())
            finalCount++;
        else
            normalCount++;
    }
    if(normalCount == 0)
        throw logic_error("locations.txt 至少要有一個一般地點（final=0）");
    if(finalCount == 0)
        throw logic_error("locations.txt 至少要有一個最終地點（final=1）");

    // 檢查每個事件指定的男主角、地點、道具是否存在
    for(int i = 0; i < static_cast<int>(this->events.size()); i++)
    {
        Event* e = this->events[i];
        string name = "events.txt 中 id=" + to_string(e->getId()) + " 的事件";

        if(this->findLeadIndex(e->getLeadId()) == -1)
            throw logic_error(name + " 的 lead=" + to_string(e->getLeadId()) + " 在 characters.txt 找不到");

        int locIndex = this->findLocationIndex(e->getLocationId());
        if(locIndex == -1)
            throw logic_error(name + " 的 location=" + to_string(e->getLocationId()) + " 在 locations.txt 找不到");
        // 結局事件在最終地點演出；一般事件不能放在最終地點
        if(this->locations[locIndex].isFinal() && !this->isEndingEvent(e->getId()))
            throw logic_error(name + " 不能放在最終地點（final=1 的地點）");

        if(e->getRewardItemId() != 0 && this->findItemIndex(e->getRewardItemId()) == -1)
            throw logic_error(name + " 的 reward=" + to_string(e->getRewardItemId()) + " 在 items.txt 找不到");

        // giveN_i、needN、lackN 寫的道具都要在 items.txt 中
        vector<int> used = e->getUsedItemIds();
        for(int j = 0; j < static_cast<int>(used.size()); j++)
        {
            if(this->findItemIndex(used[j]) == -1)
                throw logic_error(name + " 用到的道具 " + to_string(used[j]) + " 在 items.txt 找不到（give、need、lack 欄位）");
        }
    }

    // 檢查代號沒有重複（有多位男主角時，資料是好幾個人分開填的，容易撞號）
    for(int i = 0; i < static_cast<int>(this->leads.size()); i++)
    {
        if(this->findLeadIndex(this->leads[i].getId()) != i)
            throw logic_error("characters.txt 中 id=" + to_string(this->leads[i].getId()) + " 重複了");
    }
    for(int i = 0; i < static_cast<int>(this->locations.size()); i++)
    {
        if(this->findLocationIndex(this->locations[i].getId()) != i)
            throw logic_error("locations.txt 中 id=" + to_string(this->locations[i].getId()) + " 重複了");
    }
    for(int i = 0; i < static_cast<int>(this->events.size()); i++)
    {
        for(int j = 0; j < i; j++)
        {
            if(this->events[j]->getId() == this->events[i]->getId())
                throw logic_error("events.txt 中 id=" + to_string(this->events[i]->getId()) + " 重複了");
        }
    }

    // 檢查每位男主角都有事件、有結局，而且結局的地點是最終地點
    for(int i = 0; i < static_cast<int>(this->leads.size()); i++)
    {
        int leadId = this->leads[i].getId();
        bool hasEvent = false;
        for(int j = 0; j < static_cast<int>(this->events.size()); j++)
        {
            if(this->events[j]->getLeadId() == leadId && !this->isEndingEvent(this->events[j]->getId()))
                hasEvent = true;
        }
        if(!hasEvent)
            throw logic_error("events.txt 中沒有 lead=" + to_string(leadId) + " 的事件，這位男主角無法遊玩");

        int endingIndex = this->findEndingIndex(leadId);
        if(endingIndex == -1)
            throw logic_error("endings.txt 中沒有 lead=" + to_string(leadId) + " 的結局");

        const DataRecord& ending = this->endingRecords[endingIndex];
        int locIndex = this->findLocationIndex(ending.getInt("location"));
        if(locIndex == -1)
            throw logic_error(ending.where("location") + " 在 locations.txt 找不到");
        if(!this->locations[locIndex].isFinal())
            throw logic_error(ending.where("location") + " 必須是最終地點（final=1 的地點）");

        // he_event、be_event 要是 events.txt 中這位男主角的事件
        string keys[2] = {"he_event", "be_event"};
        for(int k = 0; k < 2; k++)
        {
            int eventId = this->readEndingEventId(ending, keys[k]);
            if(eventId == 0)
                continue;
            int eventIndex = this->findEventIndex(eventId);
            if(eventIndex == -1)
                throw logic_error(ending.where(keys[k]) + " 的事件 " + to_string(eventId) + " 在 events.txt 找不到");
            if(this->events[eventIndex]->getLeadId() != leadId)
                throw logic_error(ending.where(keys[k]) + " 的事件 " + to_string(eventId) + " 不是這位男主角的事件");
        }
    }
}

// =====================================================================
// 遊戲流程
// =====================================================================

void Game::run(const string& knownName) noexcept(false)
{
    clearScreen();
    // 若是第一次玩，則顯示介紹並輸入名字；若是「再玩一次」，則沿用名字，直接選男主
    if(knownName == "")
        this->showIntro();   // 1. 介紹文字
    else
        this->player.setName(knownName);
    this->chooseLead();      // 2. 介紹角色
    this->prepareRoute();
    this->prepareEnding();

    // 3、4. 若還有事件沒通關，則一直回到主界面
    while(!this->isRouteCompleted())
        this->showMainMenu();

    int finalId = this->showCompletion();  // 5. 所有東西都完成（中繼畫面）
    this->showFinalLocation(finalId);      //    進入最終地點、結算好感度
    this->showEnding();                    // 6. 結局介面（HE / BE）
}

// 1. 介紹文字
void Game::showIntro()
{
    printLogo();
    printHeader(this->title);
    printBox("遊戲介紹", this->introText);
    printBlankLine();
    printBox("遊戲規則", this->rulesText);
    printBlankLine();

    string name = readLine("輸入名字：");
    // 若玩家什麼都沒輸入，則重新詢問
    while(name == "")
        name = readLine("名字不能空白，請再輸入一次：");
    this->player.setName(name);

    printBlankLine();
    printText(accentText(name) + " 你好！歡迎來到台大。");
    waitEnter();
}

// 2. 介紹角色
void Game::chooseLead()
{
    printHeader("角色介紹");
    for(int i = 0; i < static_cast<int>(this->leads.size()); i++)
    {
        printBlankLine();
        printOption(i + 1, this->leads[i].getName());
        printBox("角色敘述", this->leads[i].getDescription());
    }
    printBlankLine();

    int choice = readNumber("輸入你要的男主：", 1, static_cast<int>(this->leads.size()));
    this->leadIndex = choice - 1;

    printBlankLine();
    printBox("你的選擇", this->leads[this->leadIndex].getChooseText());
    waitEnter();
}

// 3. 主界面
void Game::showMainMenu()
{
    printHeader("主界面｜玩家 " + this->player.getName());

    // 畫面夠寬時分成兩欄：左欄是可以點擊的校園地圖，右欄是事件清單與目前狀態
    CampusMap map;
    beginTwoColumns();
    printSection("校園地圖");
    this->showMap(map, false);
    nextColumn();
    printSection("事件清單（已通關 " + to_string(this->countCompleted()) + "/"
                 + to_string(this->route.size()) + "）");
    this->showEventList();
    printSection("目前狀態");
    this->showStatus();
    endTwoColumns();
    printBlankLine();

    int locationId = this->readLocationId(map, false);
    Location& place = this->locations[this->findLocationIndex(locationId)];
    Event* event = this->findRouteEvent(locationId);

    printBlankLine();
    // 若是這位男主角的最終地點，則要等所有事件完成才開放
    if(locationId == this->finalLocationId)
    {
        printText(place.getName() + " 要等所有事件都完成後才會開放。");
        waitEnter();
        return;
    }
    // 若這個地點沒有事件（其他男主角故事裡的地點），則提示後回到主界面
    if(event == nullptr)
    {
        printText(place.getName() + " 不在" + this->leads[this->leadIndex].getName()
                  + "的故事裡，去別的地方看看吧。");
        waitEnter();
        return;
    }
    if(event->getState() == LOCKED)
    {
        printText(place.getName() + " 的事件還沒開放，先完成其他事件吧。");
        waitEnter();
        return;
    }
    if(event->getState() == COMPLETED)
    {
        printText(place.getName() + " 的事件已經通關了。");
        waitEnter();
        return;
    }

    printText("你將進入 " + place.getName());
    waitEnter();
    this->playEvent(event);
}

// 4. 地點 -> 事件 -> 回主界面
void Game::playEvent(Event* event)
{
    Location& place = this->locations[this->findLocationIndex(event->getLocationId())];
    MaleLead& lead = this->leads[this->leadIndex];

    printHeader(place.getName());
    printBox("地點", place.getDescription());

    // 多型：event 可能是 ChoiceEvent 或之後新增的其他事件，會呼叫到各自的 play()
    // 先告訴事件玩家有哪些道具，有道具條件的對話段落才知道要不要出現
    event->setOwnedItems(this->player.getItemIds());
    int score = event->play(this->player.getName());

    // e. 分數 -> 好感度
    int before = lead.getAffection();
    lead.addAffection(score);
    int familiarityChange = event->getFamiliarityScore();
    lead.addFamiliarity(familiarityChange);

    // 好感度有上下限，所以實際變化可能和分數不同（例如已經是 0 又扣分）
    int change = lead.getAffection() - before;
    printSection("事件結算");
    printField("本次分數", string(score >= 0 ? "+" : "") + to_string(score));
    printField("好感度", string(change >= 0 ? "+" : "") + to_string(change) + "  "
               + heartBar(lead.getAffection(), AFFECTION_MAX));
    printField("熟悉度", string(familiarityChange >= 0 ? "+" : "") + to_string(familiarityChange)
               + mutedText("（目前 " + to_string(lead.getFamiliarity()) + "）"));

    // f. 布林值 -> 道具：若事件觸發了道具、有設定獎勵、玩家還沒有這個道具，則發給玩家
    int itemId = event->getRewardItemId();
    if(event->getItemFlag() && itemId != 0 && !this->player.hasItem(itemId))
    {
        Item& item = this->items[this->findItemIndex(itemId)];
        this->player.addItem(item);
        printBlankLine();
        printBox("獲得道具｜" + item.getName(), item.getDescription());
    }
    // 選項直接給的道具（giveN_i）
    vector<int> gained = event->getGainedItems();
    for(int i = 0; i < static_cast<int>(gained.size()); i++)
    {
        if(this->player.hasItem(gained[i]))
            continue;
        Item& item = this->items[this->findItemIndex(gained[i])];
        this->player.addItem(item);
        printBlankLine();
        printBox("獲得道具｜" + item.getName(), item.getDescription());
    }

    // g. 標記通關，並開放下一個事件
    event->setState(COMPLETED);
    this->unlockNextEvent();
    waitEnter();
}

// 5. 所有東西都完成：中繼畫面（不是主界面，不需要輸入代號）
int Game::showCompletion()
{
    printHeader("所有事件都完成了！");

    // 和主界面一樣：畫面夠寬時分成兩欄
    CampusMap map;
    beginTwoColumns();
    printSection("地圖上出現了新的地點");
    this->showMap(map, true);
    nextColumn();
    printSection("事件清單（已通關 " + to_string(this->countCompleted()) + "/"
                 + to_string(this->route.size()) + "）");
    this->showEventList();
    printSection("目前狀態");
    this->showStatus();
    endTwoColumns();
    printBlankLine();

    // 最終地點由 endings.txt 中這位男主角的 location= 決定；玩家點它（或按 1）才前往
    int locationId = this->readLocationId(map, true);
    printBlankLine();
    printText("即將前往 " + this->locations[this->findLocationIndex(locationId)].getName());
    waitEnter();
    return locationId;
}

// 5→6 之間：進入最終地點，結算好感度
void Game::showFinalLocation(int finalLocationId)
{
    Location& place = this->locations[this->findLocationIndex(finalLocationId)];
    MaleLead& lead = this->leads[this->leadIndex];

    printHeader(place.getName());
    printBox("地點", place.getDescription());
    printSection("結算好感度");
    printField("攻略對象", lead.getName());
    printField("好感度", heartBar(lead.getAffection(), AFFECTION_MAX));
    printField("熟悉度", to_string(lead.getFamiliarity()));
    printBlankLine();
    printText(mutedText("結算完成，即將進入結局……"));
    // 下一個畫面（走路畫面）會依視窗大小縮放，視窗越大小人畫得越清楚
    if(canUseLiveScreen())
        printText(accentText("建議把終端機視窗放到全螢幕，畫面更清楚"));
    waitEnter();
}

// 6. 結局介面
void Game::showEnding()
{
    MaleLead& lead = this->leads[this->leadIndex];

    // 最後的選擇：女主角走向出口（BE）或走向男主角（好感度和熟悉度都達到門檻才是 HE，否則 BE）
    bool reachHE = lead.getAffection() >= this->heThreshold && lead.getFamiliarity() >= this->heFamiliarity;
    WalkScene walk(lead.getSprite(), lead.getName());
    if(walk.play(reachHE))
    {
        printHeader("HAPPY ENDING｜" + this->heTitle);
        printBlankLine();
        printText(this->heText);
        if(this->heEventId != 0)
            this->playEndingEvent(this->heEventId);
    }
    else
    {
        printHeader("BAD ENDING｜" + this->beTitle);
        printBlankLine();
        printText(this->beText);
        if(this->beEventId != 0)
            this->playEndingEvent(this->beEventId);
    }
    printBlankLine();
    printDivider();
    printBlankLine();
    printText("遊戲結束，謝謝 " + accentText(this->player.getName()) + " 遊玩！");
    printBlankLine();
}

// =====================================================================
// 流程輔助
// =====================================================================

string Game::getPlayerName() const
{
    return this->player.getName();
}

void Game::showMap(CampusMap& map, bool finalOnly) const
{
    // 彩色地圖：所有男主角故事中的地點都畫上去，依照這位男主角的進度決定狀態
    for(int i = 0; i < static_cast<int>(this->locations.size()); i++)
    {
        const Location& place = this->locations[i];
        Event* event = this->findRouteEvent(place.getId());
        LandmarkState state = MAP_LOCKED;   // 其他男主角的地點、這位男主角之後才去的地點
        if(place.getId() == this->finalLocationId && finalOnly)
            state = MAP_NEW;
        else if(event != nullptr && event->getState() == COMPLETED)
            state = MAP_DONE;
        else if(event != nullptr && event->getState() == AVAILABLE)
            state = MAP_OPEN;
        map.addLandmark(place, state, place.getId() == this->finalLocationId);
    }

    // 文字版地圖（終端機不能顯示彩色地圖時使用）
    vector<string> fallback;
    if(finalOnly)
    {
        // 全部完成後，只列這位男主角的最終地點，並標 NEW
        const Location& place = this->locations[this->findLocationIndex(this->finalLocationId)];
        fallback.push_back("★ " + place.getName() + "  " + highlightText("NEW"));
    }
    else
    {
        // 事件階段：只列這位男主角路線會去的地點，從 1 開始重新編號
        for(int i = 0; i < static_cast<int>(this->mapLocationIds.size()); i++)
        {
            int locationId = this->mapLocationIds[i];
            const Location& place = this->locations[this->findLocationIndex(locationId)];
            Event* event = this->findRouteEvent(locationId);

            // 地點後面標示事件狀態：還沒開放的標（未開放），通關的標（已通關）
            string name = place.getName();
            if(event->getState() == LOCKED)
                name = name + mutedText("（未開放）");
            else if(event->getState() == COMPLETED)
                name = name + mutedText("（已通關）");
            fallback.push_back(name);
        }
    }
    printMap(map.render(), fallback);
}

void Game::showEventList() const
{
    for(int i = 0; i < static_cast<int>(this->route.size()); i++)
    {
        Event* e = this->route[i];
        string placeName = this->locations[this->findLocationIndex(e->getLocationId())].getName();

        // 狀態符號：◎ 已通關、NEW 可前往、· 未開放（和地圖一樣；補空白讓三種符號一樣寬，標題才會對齊）
        string marker;
        if(e->getState() == COMPLETED)
            marker = accentText("◎") + "  ";
        else if(e->getState() == AVAILABLE)
            marker = accentText("NEW");
        else
            marker = mutedText("·") + "  ";

        // 若事件還沒開放，則不顯示標題，保留神秘感
        // 狀態文字和地圖一樣：已通關用淡色標示，可前往的不另外標示
        string line = to_string(i + 1) + ". ";
        if(e->getState() == LOCKED)
            line = line + mutedText("？？？（未開放）");
        else if(e->getState() == COMPLETED)
            line = line + e->getTitle() + "＠" + placeName + mutedText("（已通關）");
        else
            line = line + e->getTitle() + "＠" + placeName;
        printItem(marker, line);
    }
}

void Game::showStatus() const
{
    // 多型：用父類別指標陣列存放不同的角色，呼叫 showProfile() 時會執行各自的版本
    const Character* who[2] = {&this->leads[this->leadIndex], &this->player};
    for(int i = 0; i < 2; i++)
        who[i]->showProfile();
}

void Game::prepareRoute() noexcept(false)
{
    int leadId = this->leads[this->leadIndex].getId();
    this->route.clear();
    // 依照 events.txt 中的順序，挑出屬於這位男主角的事件
    for(int i = 0; i < static_cast<int>(this->events.size()); i++)
    {
        // 結局事件（endings.txt 的 he_event、be_event）在結局時才演，不放進事件清單
        if(this->events[i]->getLeadId() == leadId && !this->isEndingEvent(this->events[i]->getId()))
        {
            this->events[i]->setState(LOCKED);
            this->route.push_back(this->events[i]);
        }
    }
    if(this->route.size() == 0)
        throw logic_error("events.txt 中沒有 lead=" + to_string(leadId) + " 的事件，這位男主角無法遊玩");

    // 一開始只開放第一個事件
    this->route[0]->setState(AVAILABLE);

    // 整理地圖上要顯示的地點：依事件順序，同一個地點只列一次
    this->mapLocationIds.clear();
    for(int i = 0; i < static_cast<int>(this->route.size()); i++)
    {
        int locationId = this->route[i]->getLocationId();
        bool found = false;
        for(int j = 0; j < static_cast<int>(this->mapLocationIds.size()); j++)
        {
            if(this->mapLocationIds[j] == locationId)
                found = true;
        }
        if(!found)
            this->mapLocationIds.push_back(locationId);
    }
}

void Game::prepareEnding() noexcept(false)
{
    // checkData() 已確認每位男主角都有結局，這裡取出玩家所選男主角的那一筆
    const DataRecord& ending = this->endingRecords[this->findEndingIndex(this->leads[this->leadIndex].getId())];
    this->finalLocationId = ending.getInt("location");
    this->heThreshold = ending.getInt("he_threshold");
    // he_familiarity 可以不寫，不寫就只看好感度
    this->heFamiliarity = 0;
    if(ending.hasKey("he_familiarity"))
        this->heFamiliarity = ending.getInt("he_familiarity");
    this->heTitle = ending.getText("he_title");
    this->heText = ending.getText("he_text");
    this->beTitle = ending.getText("be_title");
    this->beText = ending.getText("be_text");
    this->heEventId = this->readEndingEventId(ending, "he_event");
    this->beEventId = this->readEndingEventId(ending, "be_event");
}

void Game::unlockNextEvent()
{
    // 目前規則：依照 events.txt 的順序，一次開放一個事件
    // TODO(沈)：之後若有好感度門檻、道具條件，可以在這裡判斷
    for(int i = 0; i < static_cast<int>(this->route.size()); i++)
    {
        if(this->route[i]->getState() == LOCKED)
        {
            this->route[i]->setState(AVAILABLE);
            return;
        }
    }
}

int Game::countCompleted() const
{
    int count = 0;
    for(int i = 0; i < static_cast<int>(this->route.size()); i++)
    {
        if(this->route[i]->getState() == COMPLETED)
            count++;
    }
    return count;
}

bool Game::isRouteCompleted() const
{
    return this->countCompleted() == static_cast<int>(this->route.size());
}

int Game::readLocationId(const CampusMap& map, bool finalOnly) const
{
    int count = static_cast<int>(this->mapLocationIds.size());
    if(finalOnly)
        count = 1;

    while(true)
    {
        MapInput input = readMapInput("要去哪裡？", count);

        // 按數字鍵（或輸入編號）：換回真正的地點代號
        if(input.number > 0)
        {
            if(finalOnly)
                return this->finalLocationId;
            return this->mapLocationIds[input.number - 1];
        }

        // 點擊地圖：若點到地點，則回傳它的代號；若點到草地或路，則再等一次
        int locationId = map.locationAt(input.column, input.row);
        if(locationId == -1)
            continue;
        // 全部完成後只能前往最終地點
        if(finalOnly && locationId != this->finalLocationId)
            continue;
        return locationId;
    }
}

int Game::findEndingIndex(int leadId) const
{
    for(int i = 0; i < static_cast<int>(this->endingRecords.size()); i++)
    {
        if(this->endingRecords[i].getInt("lead") == leadId)
            return i;
    }
    return -1;
}

int Game::findEventIndex(int eventId) const
{
    for(int i = 0; i < static_cast<int>(this->events.size()); i++)
    {
        if(this->events[i]->getId() == eventId)
            return i;
    }
    return -1;
}

bool Game::isEndingEvent(int eventId) const
{
    for(int i = 0; i < static_cast<int>(this->endingRecords.size()); i++)
    {
        if(this->readEndingEventId(this->endingRecords[i], "he_event") == eventId
           || this->readEndingEventId(this->endingRecords[i], "be_event") == eventId)
            return true;
    }
    return false;
}

int Game::readEndingEventId(const DataRecord& ending, const string& key) const noexcept(false)
{
    if(!ending.hasKey(key))
        return 0;
    return ending.getInt(key);
}

void Game::playEndingEvent(int eventId)
{
    Event* event = this->events[this->findEventIndex(eventId)];
    printBlankLine();
    waitEnter();
    event->setOwnedItems(this->player.getItemIds());
    // 結局已經依好感度決定好了，結局事件的選項只改變他的回應，所以分數不使用
    event->play(this->player.getName());
}

Event* Game::findRouteEvent(int locationId) const
{
    for(int i = 0; i < static_cast<int>(this->route.size()); i++)
    {
        if(this->route[i]->getLocationId() == locationId)
            return this->route[i];
    }
    return nullptr;
}

int Game::findLocationIndex(int locationId) const
{
    for(int i = 0; i < static_cast<int>(this->locations.size()); i++)
    {
        if(this->locations[i].getId() == locationId)
            return i;
    }
    return -1;
}

int Game::findItemIndex(int itemId) const
{
    for(int i = 0; i < static_cast<int>(this->items.size()); i++)
    {
        if(this->items[i].getId() == itemId)
            return i;
    }
    return -1;
}

int Game::findLeadIndex(int leadId) const
{
    for(int i = 0; i < static_cast<int>(this->leads.size()); i++)
    {
        if(this->leads[i].getId() == leadId)
            return i;
    }
    return -1;
}
