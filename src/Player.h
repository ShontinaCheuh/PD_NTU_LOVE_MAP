#ifndef PLAYER_H
#define PLAYER_H

#include <string>
#include <vector>
#include "Character.h"
#include "Item.h"

// =====================================================================
// Player：玩家本人，繼承 Character
//
// 由助教提供的 Player 修改而來：
//   - level、experience 是戰鬥遊戲用的，先拿掉
//   - 改成管理玩家擁有的道具（初步架構主界面的「目前擁有的道具」）
// 好感度、熟悉度是「玩家和某位男主角之間」的數值，所以放在 MaleLead。
// =====================================================================

class Player : public Character
{
private:
    std::vector<Item> items;   // 玩家目前擁有的道具

public:
    Player(const std::string& n);

    // 遊戲開始時玩家輸入名字後設定
    void setName(const std::string& n);

    void addItem(const Item& item);
    bool hasItem(int itemId) const;
    // 玩家擁有的所有道具代號（給事件判斷 needN、lackN）
    std::vector<int> getItemIds() const;

    // 覆寫 Character::showProfile()：顯示玩家名字與擁有的道具
    void showProfile() const;
};

#endif
