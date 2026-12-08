#ifndef CAMPUSMAP_H
#define CAMPUSMAP_H

#include <string>
#include <vector>
#include "Location.h"

// =====================================================================
// CampusMap：主界面左邊那張「彩色像素校園地圖」
//
// 地圖是 84 x 56 個像素。終端機一格字比較高，所以一格用「▀」畫上下兩個像素：
// 文字顏色是上面的像素、背景色是下面的像素，84 x 56 個像素剛好是 84 欄 x 28 行。
//
// 使用方式（Game 每次畫主界面都重新做一張）：
//   1. CampusMap map;                       // 先畫好草地、椰林大道、樹等固定的背景
//   2. map.addLandmark(地點, 狀態, 是否為最終地點);  // 把每個地點的圖示依狀態加上去
//   3. printMap(map.render(), 文字版地圖);  // render() 回傳 28 行彩色文字
//   4. 玩家點擊後，map.locationAt(欄, 行) 回傳點到哪個地點
// =====================================================================

// 地點在地圖上的狀態
enum LandmarkState
{
    MAP_LOCKED,   // 未開放：圖示變成灰階，點了會提示還不能去
    MAP_DONE,     // 已通關：彩色，標籤前面有 ◎
    MAP_OPEN,     // 可前往：彩色，標籤是實心的玫瑰色並標 NEW
    MAP_NEW       // 全部完成後開放的最終地點：和可前往一樣標 NEW，畫在最上層
};

// 一個像素的顏色
struct Pixel
{
    int r;
    int g;
    int b;
};

class CampusMap
{
private:
    // 地圖上的一個地點圖示
    struct Landmark
    {
        int locationId;
        std::string name;
        std::string icon;
        int x;        // 圖示範圍（用來判斷有沒有點到）
        int y;
        int width;
        int height;
        std::string wall;
        std::string roof;
        LandmarkState state;
        bool goal;    // 是否是這位男主角的最終地點（標籤前面加 ★）
    };

    std::vector<Pixel> pixels;          // WIDTH * HEIGHT 個像素，一列一列存
    std::vector<Landmark> landmarks;
    bool greyMode;                      // 正在畫未開放的地點時為 true，顏色會變灰

    // 畫圖的小工具（座標都是像素）
    void setPixel(int x, int y, const std::string& color);
    void fillRect(int x, int y, int w, int h, const std::string& color);
    void fillEllipse(double cx, double cy, double rx, double ry, const std::string& color);

    void drawBackground();
    void drawTree(int x, int y);
    void drawPalm(int x, int y);
    void drawBuilding(int x, int y, int w, int h, const std::string& wall, const std::string& roof);
    void drawLibrary(int x, int y);
    void drawSteps(int x, int y);
    void drawLake(int x, int y);
    void drawLawn(int x, int y);
    void drawField(int x, int y);
    void drawShop(int x, int y);
    void drawLandmark(const Landmark& mark);

    // 標籤：文字內容、放在第幾欄第幾行
    std::string labelText(const Landmark& mark) const;
    void labelPosition(const Landmark& mark, int& column, int& row) const;

public:
    static const int WIDTH = 84;    // 地圖寬（像素 = 欄）
    static const int HEIGHT = 56;   // 地圖高（像素），畫出來是 HEIGHT / 2 行

    CampusMap();

    // 把一個地點加到地圖上；沒有地圖欄位的地點會被略過。
    // goal 為 true 表示這是這位男主角的最終地點，標籤前面會加 ★。
    // 若和已經加入的地點畫在同一個位置（例如兩個「總圖前階梯」），則只留下比較重要的狀態
    void addLandmark(const Location& place, LandmarkState state, bool goal);

    // 畫出整張地圖，回傳 HEIGHT / 2 行含顏色控制碼的文字，再加一行圖例
    std::vector<std::string> render();

    // 第 column 欄、第 row 行（從 0 開始）是哪個地點，沒有點到地點時回傳 -1
    int locationAt(int column, int row) const;
};

#endif
