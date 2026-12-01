#include <iostream>
#include "Player.h"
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

void Player::showProfile() const
{
    cout << "目前擁有的道具：";
    // 若還沒有任何道具，則顯示（無）
    if(this->items.size() == 0)
        cout << "（無）";
    for(int i = 0; i < static_cast<int>(this->items.size()); i++)
    {
        if(i > 0)
            cout << "、";
        cout << this->items[i].getName();
    }
    cout << endl;
}
