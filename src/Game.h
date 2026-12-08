#ifndef GAME_H
#define GAME_H

#include <string>
#include <vector>
#include "Player.h"
#include "MaleLead.h"
#include "Location.h"
#include "Item.h"
#include "Event.h"
#include "CampusMap.h"

// =====================================================================
// Game：遊戲本體，負責讀取所有資料，並依照初步架構的 6 個畫面串起整個流程
//
// 由助教提供的 Game 修改而來：
//   - 一樣用 vector 管理遊戲中的物件
//   - 助教的 Game 在建構時就傳入玩家名字；我們的流程是「先看介紹、再輸入名字」，
//     所以改成在 showIntro() 裡才設定玩家名字
//   - Enemy 換成 MaleLead；另外新增 Location、Event
//
// 畫面與函式的對應（初步架構）：
//   1. 介紹文字   showIntro()
//   2. 介紹角色   chooseLead()
//   3. 主界面     showMainMenu()   → 點地圖選地點 → playEvent()（第 4 步）
//   5. 全部完成   showCompletion()      中繼畫面（不是主界面），顯示新出現的最終地點
//                 showFinalLocation()   進入最終地點，結算好感度
//   6. 結局介面   showEnding()          依好感度顯示 HE 或 BE（可以接一個結局事件，讓結局也有選項）
// =====================================================================

class Game
{
private:
    Player player;
    std::vector<MaleLead> leads;
    std::vector<Location> locations;
    std::vector<Item> items;
    // 事件用父類別指標存，才能同時放不同種類的事件（ChoiceEvent、之後的 KeywordEvent…）
    // 這些物件是 new 出來的，由 ~Game() 負責 delete
    std::vector<Event*> events;
    // 玩家選定男主角後要走的事件，只是指向 events 裡的物件，不需要另外 delete
    std::vector<Event*> route;
    // 主界面地圖上要顯示的地點代號（只有這位男主角路線會去的地點，依事件順序）
    // 地圖上的編號 1、2、3… 就是這個 vector 的位置 + 1
    std::vector<int> mapLocationIds;
    int leadIndex;            // 玩家選的男主角在 leads 中的位置

    // 來自 intro.txt
    std::string title;
    std::string introText;
    std::string rulesText;
    // 來自 endings.txt：每位男主角各有一筆結局，先全部讀進來，選定男主角後再取出他的那一筆
    std::vector<DataRecord> endingRecords;
    int finalLocationId;     // 這位男主角的最終地點
    int heThreshold;
    int heFamiliarity;       // 進入 HE 需要的熟悉度（endings.txt 沒寫就是 0）
    std::string heTitle;
    std::string heText;
    std::string beTitle;
    std::string beText;
    int heEventId;           // HE 要接著演的事件（endings.txt 的 he_event，0 = 沒有，只顯示 he_text）
    int beEventId;           // BE 要接著演的事件（be_event）

    // ---------- 讀取資料（Game.cpp 上半部） ----------
    void loadIntro() noexcept(false);
    void loadLeads() noexcept(false);
    void loadLocations() noexcept(false);
    void loadItems() noexcept(false);
    void loadEvents() noexcept(false);
    void loadEndings() noexcept(false);
    // 檢查資料之間的對應是否正確，例如事件指定的地點是否存在
    void checkData() const noexcept(false);
    // 依照 type 欄位決定要 new 哪一種事件
    Event* createEvent(const DataRecord& record) const noexcept(false);
    void deleteEvents();

    // ---------- 畫面（Game.cpp 下半部） ----------
    void showIntro();
    void chooseLead();
    void showMainMenu();
    int showCompletion();
    void showFinalLocation(int finalLocationId);
    void showEnding();

    // ---------- 流程輔助 ----------
    void showMap(CampusMap& map, bool finalOnly) const;
    void showEventList() const;
    void showStatus() const;
    void playEvent(Event* event);
    void prepareRoute() noexcept(false);
    void prepareEnding() noexcept(false);
    void unlockNextEvent();
    int countCompleted() const;
    bool isRouteCompleted() const;
    int readLocationId(const CampusMap& map, bool finalOnly) const;
    int findEndingIndex(int leadId) const;
    int findEventIndex(int eventId) const;
    // 這個事件是不是某個結局要演的事件（he_event、be_event）；結局事件不會出現在事件清單裡
    bool isEndingEvent(int eventId) const;
    // 讀結局的 he_event、be_event（沒寫回傳 0）
    int readEndingEventId(const DataRecord& ending, const std::string& key) const noexcept(false);
    // 演出結局事件：告訴事件玩家有哪些道具，再呼叫 play()（結局事件的分數不會改變好感度）
    void playEndingEvent(int eventId);
    Event* findRouteEvent(int locationId) const;
    int findLocationIndex(int locationId) const;
    int findItemIndex(int itemId) const;
    int findLeadIndex(int leadId) const;

public:
    // 建立遊戲時就讀取 data/ 中所有資料；資料有錯會丟出例外
    Game() noexcept(false);
    ~Game();

    // 遊戲裡有 new 出來的事件，如果 Game 被複製，兩個 Game 會 delete 同一批事件，
    // 所以禁止複製（第 12 週 copy constructor 與 assignment operator 的問題）
    Game(const Game& g) = delete;
    Game& operator=(const Game& g) = delete;

    // 從頭到尾跑一次遊戲；knownName 是空字串表示第一次玩（會顯示介紹、輸入名字），
    // 否則表示「再玩一次」，沿用這個名字、直接從選男主開始
    void run(const std::string& knownName) noexcept(false);

    std::string getPlayerName() const;
};

#endif
