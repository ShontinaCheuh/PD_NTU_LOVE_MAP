#ifndef LOCATION_H
#define LOCATION_H

#include <string>
#include "DataLoader.h"

// =====================================================================
// Location：校園地圖上的一個地點
// 資料來源：data/locations.txt
//
// 一般地點：事件都完成前顯示在地圖上，進去後觸發該地點的事件。
// 最終地點（final=1）：所有事件完成後才開放（初步架構第 5 步的 NEW），
//                      進去後結算好感度、進入結局。
//
// 地圖欄位（map_ 開頭，可省略）：決定這個地點畫在彩色校園地圖的哪裡、長什麼樣子。
// 沒寫 map_icon 的地點不會出現在彩色地圖上，但還是可以用編號前往。
// =====================================================================

class Location
{
private:
    int id;
    std::string name;
    std::string description;
    bool finalLocation;   // 是否為最終地點

    std::string mapIcon;  // 地圖上的圖示種類，空字串表示不畫在地圖上
    int mapX;             // 圖示左上角在地圖上的位置（像素）
    int mapY;
    int mapWidth;         // 建築物的寬、高（只有 building 會用到）
    int mapHeight;
    std::string mapColor; // 建築物牆壁顏色，例如 #f3ead6
    std::string mapRoof;  // 建築物屋頂顏色

public:
    // 從 locations.txt 的一筆資料建立地點；地圖欄位寫錯時丟出例外
    Location(const DataRecord& record) noexcept(false);

    int getId() const;
    std::string getName() const;
    std::string getDescription() const;
    bool isFinal() const;

    bool hasMapIcon() const;
    std::string getMapIcon() const;
    int getMapX() const;
    int getMapY() const;
    int getMapWidth() const;
    int getMapHeight() const;
    std::string getMapColor() const;
    std::string getMapRoof() const;
};

#endif
