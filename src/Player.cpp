#include <iostream>
#include "Player.h"
#include "ConsoleUI.h"
using namespace std;

Player::Player(const string& n) : Character(n, "玩家")
{
}

void Player::setName(const string& n)
{
    this->name = n;
}

void Player::addItem(const Item& item)
{
    this->items.push_back(item);
}

bool Player::hasItem(int itemId) const
{
    for(int i = 0; i < static_cast<int>(this->items.size()); i++)
    {
        if(this->items[i].getId() == itemId)
            return true;
    }
    return false;
}

vector<int> Player::getItemIds() const
{
    vector<int> ids;
    for(int i = 0; i < static_cast<int>(this->items.size()); i++)
        ids.push_back(this->items[i].getId());
    return ids;
}

void Player::showProfile() const
{
    string list = "";
    // 若還沒有任何道具，則顯示（無）；否則用頓號把道具名稱串起來
    if(this->items.size() == 0)
        list = "（無）";
    for(int i = 0; i < static_cast<int>(this->items.size()); i++)
    {
        if(i > 0)
            list = list + "、";
        list = list + this->items[i].getName();
    }
    printField("擁有道具", list);
}
