#ifndef ITEM_H
#define ITEM_H

#include <string>
#include "DataLoader.h"

// =====================================================================
// Item：遊戲中可以獲得、持有的道具
//
// 由助教提供的 Item 修改而來：保留 name 與 getName()，
// 另外加上 id（讓事件可以用代號指定獎勵道具）和 description。
// 資料來源：data/items.txt
// =====================================================================

class Item
{
private:
    int id;
    std::string name;
    std::string description;

public:
    // 從 items.txt 的一筆資料建立道具
    Item(const DataRecord& record);

    int getId() const;
    std::string getName() const;
    std::string getDescription() const;
};

#endif
