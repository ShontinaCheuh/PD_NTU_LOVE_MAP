#ifndef CHARACTER_H
#define CHARACTER_H

#include <string>

// =====================================================================
// Character：所有角色（玩家、男主角）的基礎類別，是純粹抽象類別
//
// 由助教提供的 Character 修改而來：
//   - 保留 name 與 getName()
//   - health 改成 description：戀愛遊戲不需要血量，但每個角色都需要介紹文字
//   - attack() 改成 showProfile()：同樣是純虛擬函式，
//     玩家和男主角各自決定要顯示哪些資訊（多型）
// =====================================================================

class Character
{
protected:
    std::string name;
    std::string description;

public:
    Character(const std::string& n, const std::string& d);
    // 父類別的解構子設為 virtual，用父類別指標 delete 子類別物件時才會正確釋放
    virtual ~Character();

    std::string getName() const;
    std::string getDescription() const;

    // 顯示角色目前的狀態；每個子類別都必須自己實作
    virtual void showProfile() const = 0;
};

#endif
