#ifndef MALELEAD_H
#define MALELEAD_H

#include <string>
#include "Character.h"
#include "DataLoader.h"

// =====================================================================
// MaleLead：男主角，繼承 Character
//
// 對應助教範例中的 Enemy（同樣是「玩家以外、會和玩家互動的角色」）。
// 好感度、熟悉度記錄的是玩家和這位男主角之間的關係。
// 資料來源：data/characters.txt
//
// 【擴充方向】之後男主角變多、各自有不同的互動方式時，可以再讓
//   不同類型的男主角繼承 MaleLead，覆寫 showProfile() 或新增的虛擬函式。
// =====================================================================

class MaleLead : public Character
{
private:
    int id;
    std::string chooseText;   // 選擇這位男主角後顯示的文字（「你將和 xxx ……」）
    std::string sprite;       // 結局前走路畫面的小人圖檔名（data/sprites/ 裡，不含 .ppm）
    int affection;            // 好感度
    int familiarity;          // 熟悉度

public:
    // 從 characters.txt 的一筆資料建立男主角
    MaleLead(const DataRecord& record);

    int getId() const;
    std::string getChooseText() const;
    std::string getSprite() const;
    int getAffection() const;
    int getFamiliarity() const;

    // 增減好感度，結果會限制在 AFFECTION_MIN ~ AFFECTION_MAX 之間
    void addAffection(int amount);
    void addFamiliarity(int amount);

    // 覆寫 Character::showProfile()：顯示好感度與熟悉度
    void showProfile() const;
};

#endif
