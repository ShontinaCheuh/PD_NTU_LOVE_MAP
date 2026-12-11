#include <stdexcept>
#include "Location.h"
using namespace std;

// 檢查顏色是不是「# 加 6 個 16 進位數字」，例如 #f3ead6
static bool isHexColor(const string& text)
{
    if(text.length() != 7 || text[0] != '#')
        return false;
    for(int i = 1; i < 7; i++)
    {
        char c = text[i];
        bool digit = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
        if(!digit)
            return false;
    }
    return true;
}

Location::Location(const DataRecord& record) noexcept(false)
    : id(record.getInt("id")),
      name(record.getText("name")),
      description(record.getText("description")),
      finalLocation(record.getInt("final") == 1),
      mapIcon(""),
      mapX(0),
      mapY(0),
      mapWidth(13),
      mapHeight(7),
      mapColor("#f1e4c8"),
      mapRoof("#b8574a")
{
    // 若沒有寫 map_icon，則這個地點不畫在彩色地圖上
    if(!record.hasKey("map_icon"))
        return;

    this->mapIcon = record.getValue("map_icon");
    if(this->mapIcon != "building" && this->mapIcon != "library" && this->mapIcon != "steps"
       && this->mapIcon != "lake" && this->mapIcon != "lawn" && this->mapIcon != "field"
       && this->mapIcon != "shop")
        throw logic_error(record.where("map_icon") + " 不認得：" + this->mapIcon
                          + "（可以用 building、library、steps、lake、lawn、field、shop）");

    this->mapX = record.getInt("map_x");
    this->mapY = record.getInt("map_y");
    if(record.hasKey("map_w"))
        this->mapWidth = record.getInt("map_w");
    if(record.hasKey("map_h"))
        this->mapHeight = record.getInt("map_h");
    if(record.hasKey("map_color"))
        this->mapColor = record.getValue("map_color");
    if(record.hasKey("map_roof"))
        this->mapRoof = record.getValue("map_roof");

    if(!isHexColor(this->mapColor))
        throw logic_error(record.where("map_color") + " 要寫成 # 加 6 個 16 進位數字，例如 #f3ead6");
    if(!isHexColor(this->mapRoof))
        throw logic_error(record.where("map_roof") + " 要寫成 # 加 6 個 16 進位數字，例如 #5b7fb0");
    if(this->mapWidth < 3 || this->mapHeight < 3)
        throw logic_error(record.where("map_w") + " 和 map_h 至少要是 3");
}

int Location::getId() const
{
    return this->id;
}

string Location::getName() const
{
    return this->name;
}

string Location::getDescription() const
{
    return this->description;
}

bool Location::isFinal() const
{
    return this->finalLocation;
}

bool Location::hasMapIcon() const
{
    return this->mapIcon != "";
}

string Location::getMapIcon() const
{
    return this->mapIcon;
}

int Location::getMapX() const
{
    return this->mapX;
}

int Location::getMapY() const
{
    return this->mapY;
}

int Location::getMapWidth() const
{
    return this->mapWidth;
}

int Location::getMapHeight() const
{
    return this->mapHeight;
}

string Location::getMapColor() const
{
    return this->mapColor;
}

string Location::getMapRoof() const
{
    return this->mapRoof;
}
