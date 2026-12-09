#ifndef SPRITE_H
#define SPRITE_H

#include <string>
#include <vector>

// =====================================================================
// Sprite：結局前走路畫面的迷你小人（從 data/sprites/ 的 PPM 圖檔讀進來）
//
// 為什麼用 PPM 不用 PNG：PNG 有壓縮，C++ 要另外裝函式庫才能讀；
// PPM（P6）的檔頭後面就是一個個 r g b 數字，用 ifstream 就讀得到。
// data/sprites/ 裡同名的 .png 是原圖，.ppm 是由原圖 1:1 轉出來的（只把透明背景換成洋紅色 #FF00FF）。
//
// 讀進來之後：
//   1. 左上角那一格的顏色當成透明（背景）
//   2. 裁掉四周的透明空白，縮小到終端機畫得下的大小；所有圖用同一個比例（referenceHeight），
//      角色之間的身高差會保留，同一個角色換圖時也不會忽大忽小
//   3. 記下角色在原圖中的位置（offsetX），畫的時候對齊原圖的框，換圖時才不會左右跳動
// =====================================================================

// 小人的一個像素；empty 表示透明
struct SpritePixel
{
    int r;
    int g;
    int b;
    bool empty;
};

class Sprite
{
private:
    int width;          // 縮小後的寬（像素，也就是佔幾欄）
    int height;         // 縮小後的高（像素）
    int cellWidth;      // 在畫面上佔幾欄
    int offsetX;        // 從原圖左邊界到角色左邊，縮小後是幾欄
    int fullWidth;      // 整張原圖縮小後是幾欄（左右翻轉時用）
    int sourceHeight;   // 角色在原圖中的高度（裁掉空白後）
    std::vector<SpritePixel> pixels;

public:
    Sprite();

    // 讀一個 PPM 圖檔並縮小。角色在原圖中高 referenceHeight 像素時，縮小後是 targetHeight 像素高；
    // referenceHeight 是 0 時用這張圖自己的高度。檔案打不開或格式不對時丟出例外
    void load(const std::string& path, int targetHeight, int referenceHeight) noexcept(false);

    int getWidth() const;
    int getHeight() const;
    int getCellWidth() const;
    int getOffsetX() const;
    int getFullWidth() const;
    int getSourceHeight() const;
    // 第 row 行、第 column 個像素
    const SpritePixel& getPixel(int column, int row) const;
};

#endif
