#ifndef WALKSCENE_H
#define WALKSCENE_H

#include <string>
#include <vector>
#include "Sprite.h"

// =====================================================================
// WalkScene：結局前「走向他／走向門」的畫面
//
// 畫面是一個框框：最左邊是紫色的出口，右邊站著男主角，女主角在中間。
//   - 用 ← →（或 A、D）讓女主角左右走；按住方向鍵會一直走，放開一下子才變回正面
//   - 走到門口：出現裂開的愛心，點它（或按 Enter）→ 推門離開，BE
//   - 走到男主角身邊：出現愛心，點它（或按 Enter）→ 達到門檻就發亮（HE），否則碎掉（BE）
// 畫面會依視窗大小放大縮小：視窗越大（例如全螢幕），小人畫得越大、越清楚；視窗大小改變時也會跟著重算。
// 終端機不能即時操作（例如用檔案餵輸入測試）或視窗太小時，改成「輸入 1 或 2」的文字選擇。
//
// 畫法：每一格只印空白、用背景色上色（任何終端機都一樣，不會有橫線）；
// 也可以改成「▀」一格畫上下兩個像素，見 WalkScene.cpp 最上面的 USE_HALF_BLOCK。
// =====================================================================

class WalkScene
{
private:
    // ---------- 依視窗大小決定的尺寸（layout() 計算） ----------
    // 場景的設計以 100 x 70 像素為基準（base），視窗越大就照比例放大；scaled() 把基準座標換成實際座標
    int sceneWidth;                    // 場景寬（像素 = 欄）
    int sceneHeight;                   // 場景高（像素），畫出來是一半的行數
    std::vector<SpritePixel> canvas;   // 整個畫面（sceneWidth x sceneHeight 像素），場景和小人都畫在這裡
    Sprite girlStand;                  // 女主角：正面站立
    Sprite girlWalkA;                  // 女主角：面向右走路，腳步 A
    Sprite girlWalkB;                  // 女主角：面向右走路，腳步 B（往左走時左右翻轉）
    Sprite boyStand;                   // 男主角：正面站立
    std::string boyImage;
    std::string leadName;

    // 依視窗有幾欄、幾行決定場景大小並讀圖；視窗太小時回傳 false
    bool layout(int columns, int rows) noexcept(false);
    int scaled(int base) const;

    // ---------- 畫圖 ----------
    void put(int x, int y, const std::string& color);
    void fillRect(int x, int y, int w, int h, const std::string& color);
    void fillBase(int x, int y, int w, int h, const std::string& color);
    void drawBackground(bool doorOpen);
    void drawSprite(const Sprite& sprite, int imageLeft, bool flip);
    void drawGirl(int x, int pose, bool faceLeft);
    void drawBoy();
    void drawHeart(int x, int y, int style, int gap, int drop);
    // 依照女主角的位置畫出整個場景
    void drawAll(int girlX, int pose, bool faceLeft, bool doorOpen, bool showGirl);

    // ---------- 輸出 ----------
    std::vector<std::string> sceneLines() const;
    void present(const std::vector<std::string>& footer) const;

    // 文字版：輸入 1 或 2；回傳 true 表示選擇走向他
    bool chooseByText() noexcept(false);

public:
    // boyImage 是男主角的小人圖檔名（data/sprites/ 裡，不含 .ppm）；圖要到 play() 知道視窗大小後才讀
    WalkScene(const std::string& boyImage, const std::string& leadName);

    // 進行走路畫面；reachHE 表示好感度、熟悉度是否已經達到 HE 門檻。
    // 回傳 true = HE（走到他身邊而且達到門檻），false = BE。圖檔讀不到時丟出例外
    bool play(bool reachHE) noexcept(false);
};

#endif
