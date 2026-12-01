#include <iostream>
#include <stdexcept>
#include "Game.h"
#include "Config.h"
#include "ConsoleUI.h"
using namespace std;

// =====================================================================
// 建立與釋放
// =====================================================================

Game::Game() noexcept(false) : player("玩家"), leadIndex(-1), heThreshold(0)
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
    vector<DataRecord> records = loadRecords("endings.txt");
    if(records.size() == 0)
        throw logic_error("endings.txt 是空的");
    this->heThreshold = records[0].getInt("he_threshold");
    this->heTitle = records[0].getText("he_title");
    this->heText = records[0].getText("he_text");
    this->beTitle = records[0].getText("be_title");
    this->beText = records[0].getText("be_text");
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

void Game::checkData() const noexcept(false)
{
    if(this->leads.size() == 0)
        throw logic_error("characters.txt 至少要有一位男主角");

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
        if(this->locations[locIndex].isFinal())
            throw logic_error(name + " 不能放在最終地點（final=1 的地點）");

        if(e->getRewardItemId() != 0 && this->findItemIndex(e->getRewardItemId()) == -1)
            throw logic_error(name + " 的 reward=" + to_string(e->getRewardItemId()) + " 在 items.txt 找不到");
    }
}

// =====================================================================
// 遊戲流程
// =====================================================================

void Game::run() noexcept(false)
{
    clearScreen();
    this->showIntro();       // 1. 介紹文字
    this->chooseLead();      // 2. 介紹角色
    this->prepareRoute();

    // 3、4. 若還有事件沒通關，則一直回到主界面
    while(!this->isRouteCompleted())
        this->showMainMenu();

    int finalId = this->showFinalMenu();   // 5. 所有東西都完成
    this->showEnding(finalId);             // 6. 結局介面
}

// 1. 介紹文字
void Game::showIntro()
{
    printLogo();
    printHeader(this->title);
    printBox("遊戲介紹", this->introText);
    cout << endl;
    printBox("遊戲規則", this->rulesText);
    cout << endl;

    string name = readLine("輸入名字：");
    // 若玩家什麼都沒輸入，則重新詢問
    while(name == "")
        name = readLine("名字不能空白，請再輸入一次：");
    this->player.setName(name);

    cout << endl << name << " 你好！歡迎來到台大。" << endl;
    waitEnter();
}

// 2. 介紹角色
void Game::chooseLead()
{
    printHeader("角色介紹");
    for(int i = 0; i < static_cast<int>(this->leads.size()); i++)
    {
        cout << endl;
        printOption(i + 1, this->leads[i].getName());
        printBox("角色敘述", this->leads[i].getDescription());
    }
    cout << endl;

    int choice = readNumber("輸入你要的男主：", 1, static_cast<int>(this->leads.size()));
    this->leadIndex = choice - 1;

    cout << endl;
    printBox("你的選擇", this->leads[this->leadIndex].getChooseText());
    waitEnter();
}

// 3. 主界面
void Game::showMainMenu()
{
    printHeader("主界面｜玩家 " + this->player.getName());
    printSection("地圖");
    this->showMap(false);
    printSection("事件清單（已通關 " + to_string(this->countCompleted()) + "/"
                 + to_string(this->route.size()) + "）");
    this->showEventList();
    printSection("目前狀態");
    this->showStatus();
    cout << endl;

    int locationId = this->readLocationId(false);
    Location& place = this->locations[this->findLocationIndex(locationId)];
    Event* event = this->findRouteEvent(locationId);

    cout << endl;
    // 若這個地點沒有事件、事件還沒開放或已經通關，則提示後回到主界面
    if(event == nullptr)
    {
        cout << place.getName() << " 目前沒有事件，去別的地方看看吧。" << endl;
        waitEnter();
        return;
    }
    if(event->getState() == LOCKED)
    {
        cout << place.getName() << " 的事件還沒開放，先完成其他事件吧。" << endl;
        waitEnter();
        return;
    }
    if(event->getState() == COMPLETED)
    {
        cout << place.getName() << " 的事件已經通關了。" << endl;
        waitEnter();
        return;
    }

    cout << "你將進入 " << place.getName() << endl;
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
    int score = event->play();

    // e. 分數 -> 好感度
    int before = lead.getAffection();
    lead.addAffection(score);
    lead.addFamiliarity(FAMILIARITY_PER_EVENT);

    // 好感度有上下限，所以實際變化可能和分數不同（例如已經是 0 又扣分）
    int change = lead.getAffection() - before;
    printSection("事件結算");
    cout << "本次分數  " << (score >= 0 ? "+" : "") << score << endl;
    printBar("好感度    " + string(change >= 0 ? "+" : "") + to_string(change), lead.getAffection(), AFFECTION_MAX);
    cout << "熟悉度    +" << FAMILIARITY_PER_EVENT << "（目前 " << lead.getFamiliarity() << "）" << endl;

    // f. 布林值 -> 道具：若事件觸發了道具、有設定獎勵、玩家還沒有這個道具，則發給玩家
    int itemId = event->getRewardItemId();
    if(event->getItemFlag() && itemId != 0 && !this->player.hasItem(itemId))
    {
        Item& item = this->items[this->findItemIndex(itemId)];
        this->player.addItem(item);
        cout << endl;
        printBox("獲得道具｜" + item.getName(), item.getDescription());
    }

    // g. 標記通關，並開放下一個事件
    event->setState(COMPLETED);
    this->unlockNextEvent();
    waitEnter();
}

// 5. 所有東西都完成（主界面）
int Game::showFinalMenu()
{
    printHeader("主界面｜所有事件都完成了！");
    printSection("地圖");
    this->showMap(true);
    printSection("事件清單（已通關 " + to_string(this->countCompleted()) + "/"
                 + to_string(this->route.size()) + "）");
    this->showEventList();
    printSection("目前狀態");
    this->showStatus();
    cout << endl;

    int locationId = this->readLocationId(true);
    cout << endl << "你將進入 " << this->locations[this->findLocationIndex(locationId)].getName() << endl;
    waitEnter();
    return locationId;
}

// 6. 結局介面
void Game::showEnding(int finalLocationId)
{
    Location& place = this->locations[this->findLocationIndex(finalLocationId)];
    MaleLead& lead = this->leads[this->leadIndex];

    printHeader(place.getName());
    printBox("地點", place.getDescription());
    printSection("結算好感度");
    printBar("好感度  ", lead.getAffection(), AFFECTION_MAX);
    cout << endl;

    // 分數 -> BE / HE：若好感度達到門檻，則進入 HE，否則進入 BE
    // TODO：之後若要「依好感度進入不同地點」或有更多結局，在這裡擴充
    printDivider();
    if(lead.getAffection() >= this->heThreshold)
    {
        cout << "   ♥♥♥  HAPPY ENDING  ♥♥♥" << endl;
        cout << "   " << this->heTitle << endl;
        printDivider();
        printBox("結局", this->heText);
    }
    else
    {
        cout << "   ♡  BAD ENDING  ♡" << endl;
        cout << "   " << this->beTitle << endl;
        printDivider();
        printBox("結局", this->beText);
    }
    cout << endl << "遊戲結束，謝謝 " << this->player.getName() << " 遊玩！" << endl << endl;
}

// =====================================================================
// 流程輔助
// =====================================================================

void Game::showMap(bool finalOnly) const
{
    for(int i = 0; i < static_cast<int>(this->locations.size()); i++)
    {
        const Location& place = this->locations[i];
        // 若是事件階段，則只列一般地點；若是全部完成後，則只列最終地點並標 NEW
        if(place.isFinal() == finalOnly)
        {
            cout << "  [" << place.getId() << "] " << place.getName();
            if(finalOnly)
                cout << "  ★ NEW";
            cout << endl;
        }
    }
}

void Game::showEventList() const
{
    for(int i = 0; i < static_cast<int>(this->route.size()); i++)
    {
        Event* e = this->route[i];
        string placeName = this->locations[this->findLocationIndex(e->getLocationId())].getName();

        // 狀態符號：◎ 已通關、★ 可前往、✕ 未開放
        if(e->getState() == COMPLETED)
            cout << "  ◎ ";
        else if(e->getState() == AVAILABLE)
            cout << "  ★ ";
        else
            cout << "  ✕ ";
        cout << i + 1 << ". ";

        // 若事件還沒開放，則不顯示標題，保留神秘感
        if(e->getState() == LOCKED)
            cout << "？？？";
        else
            cout << e->getTitle() << "＠" << placeName;
        cout << "（" << e->getStateText() << "）" << endl;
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
        if(this->events[i]->getLeadId() == leadId)
        {
            this->events[i]->setState(LOCKED);
            this->route.push_back(this->events[i]);
        }
    }
    if(this->route.size() == 0)
        throw logic_error("events.txt 中沒有 lead=" + to_string(leadId) + " 的事件，這位男主角無法遊玩");

    // 一開始只開放第一個事件
    this->route[0]->setState(AVAILABLE);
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

int Game::readLocationId(bool finalOnly) const
{
    while(true)
    {
        int id = readNumber("輸入地點代號：", 0, 999);
        int index = this->findLocationIndex(id);
        // 若代號存在，而且是現在地圖上有顯示的地點，則接受
        if(index != -1 && this->locations[index].isFinal() == finalOnly)
            return id;
        cout << "地圖上沒有這個地點，請重新輸入。" << endl;
    }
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
