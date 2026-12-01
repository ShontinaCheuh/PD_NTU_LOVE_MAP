#ifndef LOCATION_H
#define LOCATION_H

#include <string>
#include "DataLoader.h"

// =====================================================================
// Location：校園地圖上的一個地點
// 資料來源：data/locations.txt
//
// 一般地點：事件都完成前顯示在地圖上，進去後觸發該地點的事件。
// 最終地點（final=1）：所有事件完成後，地圖只顯示它（初步架構第 5 步的 NEW），
//                      進去後結算好感度、進入結局。
// =====================================================================

class Location
{
private:
    int id;
    std::string name;
    std::string description;
    bool finalLocation;   // 是否為最終地點

public:
    // 從 locations.txt 的一筆資料建立地點
    Location(const DataRecord& record);

    int getId() const;
    std::string getName() const;
    std::string getDescription() const;
    bool isFinal() const;
};

#endif
