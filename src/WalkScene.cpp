#include <cstdlib>   // strtol()
#include "WalkScene.h"
#include "Config.h"
#include "ConsoleUI.h"
using namespace std;

// =====================================================================
// 場景的大小與位置：想調整畫面改這裡
//
// 下面的位置都是以「100 x 70 像素」的場景為基準（base）。實際畫的時候依視窗大小等比例放大，
// 例如視窗夠畫 140 像素高的場景時，每個基準座標都乘以 2。
// =====================================================================
const int BASE_W = 100;       // 基準場景寬
const int BASE_H = 70;        // 基準場景高（也是最小的場景高；再小五官就看不清楚了）
const int MAX_SCENE_H = 140;  // 場景最高畫到幾像素（太大時每次重畫要印的字太多，走路會卡）
const int FEET_Y = 67;        // 角色腳底的位置
const int MALE_X = 64;        // 男主角左邊在第幾欄
const int DOOR_X = 12;        // 女主角走到這裡（含）以左算是到了門口
const int GIRL_MIN_X = 8;     // 女主角最左可以走到哪
const int STEP = 2;           // 按一次方向鍵走幾欄
const int GIRL_HEIGHT = 56;   // 女主角的高度；其他圖照同樣比例縮小
const int HEART_Y = 1;        // 愛心的上緣
const int HEART_AT_DOOR = 11; // 在門口時愛心的左邊
const int HEART_AT_HIM = 59;  // 在男主角身邊時愛心的左邊
const int IDLE_MS = 1000;     // 多久沒按方向鍵就停下來變回正面（按住方向鍵時，系統要先停一下才開始連續送出按鍵）
const int SCENE_TOP = 2;      // 場景第 0 行在畫面的第幾行（前面是標題＋上框線）
const int SCENE_LEFT = 3;     // 場景第 0 欄在畫面的第幾欄（前面是 2 格空白＋左框線）
const int EXTRA_ROWS = 8;     // 場景以外要幾行（標題、上下框線、下方最多 4 行文字，最後一行留空避免畫面捲動）
const int EXTRA_COLUMNS = 6;  // 場景以外要幾欄（左邊 2 格空白、左右框線、右邊留一點空）
// 畫法：
//   false（預設）：每一格只印空白、用背景色上色。背景色一定會填滿整格，換到哪種終端機、哪種字型都一樣；
//                 一格只有一個顏色，上下的細節是 true 的一半
//   true：一格印「▀」畫上下兩個像素，比較細緻；但有些終端機用字型畫「▀」，上半塊不剛好是半格，
//        畫面會出現一條條橫線（Mac 的「終端機」App、Claude 的終端機都會）
const bool USE_HALF_BLOCK = false;
const string BACKGROUND = "#f7eef2";   // 和遊戲的底色（粉霧主題）一樣
const string EXIT_PURPLE = "#8c7aae";  // 和「目前狀態」一樣的薰衣草紫
const string EXIT_LIGHT = "#c9bedf";

// 女主角的姿勢
const int POSE_STAND = 0;
const int POSE_WALK_A = 1;
const int POSE_WALK_B = 2;

// 愛心（H 是心、h 是亮點），以及碎掉時每一行裂開的位置
const int HEART_W = 7;
const int HEART_H = 6;
const char* HEART[HEART_H] = {
    ".HH.HH.",
    "HhHHHHH",
    "HHHHHHH",
    ".HHHHH.",
    "..HHH..",
    "...H..."
};
const int CRACK[HEART_H] = {3, 3, 4, 3, 2, 3};

// "#rrggbb" → SpritePixel
static SpritePixel hexPixel(const string& color)
{
    long value = strtol(color.c_str() + 1, nullptr, 16);
    SpritePixel p;
    p.r = (value >> 16) & 255;
    p.g = (value >> 8) & 255;
    p.b = value & 255;
    p.empty = false;
    return p;
}

static string colorOf(const SpritePixel& p, bool background)
{
    return rgbColor(p.r, p.g, p.b, background);
}

// =====================================================================
// 建立、依視窗大小決定尺寸
// =====================================================================

WalkScene::WalkScene(const string& boyImage, const string& leadName)
    : sceneWidth(0), sceneHeight(0), boyImage(boyImage), leadName(leadName)
{
}

// 基準座標 → 實際座標
int WalkScene::scaled(int base) const
{
    return base * this->sceneHeight / BASE_H;
}

bool WalkScene::layout(int columns, int rows) noexcept(false)
{
    // 場景高要是偶數（一行畫上下兩個像素），寬照 100 : 70 的比例
    int height = (rows - EXTRA_ROWS) * 2;
    int heightByWidth = (columns - EXTRA_COLUMNS) * BASE_H / BASE_W;
    if(heightByWidth < height)
        height = heightByWidth;
    if(height > MAX_SCENE_H)
        height = MAX_SCENE_H;
    height = height - height % 2;
    if(height < BASE_H)
        return false;
    if(height == this->sceneHeight)
        return true;   // 大小沒變，不用重新讀圖

    this->sceneHeight = height;
    this->sceneWidth = height * BASE_W / BASE_H;
    this->canvas.assign(this->sceneWidth * this->sceneHeight, SpritePixel());

    // 先讀女主角正面站立的圖：它的高度是所有圖共用的縮放基準
    int girlHeight = this->scaled(GIRL_HEIGHT);
    this->girlStand.load(SPRITE_FOLDER + "girl_stand.ppm", girlHeight, 0);
    int reference = this->girlStand.getSourceHeight();
    this->girlWalkA.load(SPRITE_FOLDER + "girl_walk_a.ppm", girlHeight, reference);
    this->girlWalkB.load(SPRITE_FOLDER + "girl_walk_b.ppm", girlHeight, reference);
    this->boyStand.load(SPRITE_FOLDER + this->boyImage + ".ppm", girlHeight, reference);
    return true;
}

// =====================================================================
// 畫圖
// 畫圖
// =====================================================================

void WalkScene::put(int x, int y, const string& color)
{
    if(x >= 0 && x < this->sceneWidth && y >= 0 && y < this->sceneHeight)
        this->canvas[y * this->sceneWidth + x] = hexPixel(color);
}

void WalkScene::fillRect(int x, int y, int w, int h, const string& color)
{
    for(int j = y; j < y + h; j++)
        for(int i = x; i < x + w; i++)
            this->put(i, j, color);
}

// 用基準座標畫長方形（放大後的位置和大小）
void WalkScene::fillBase(int x, int y, int w, int h, const string& color)
{
    int left = this->scaled(x);
    int top = this->scaled(y);
    this->fillRect(left, top, this->scaled(x + w) - left, this->scaled(y + h) - top, color);
}

// 底色，以及最左邊的出口：側面、半開的門（像很多遊戲的 EXIT 圖示）；doorOpen 時門開得比較大
void WalkScene::drawBackground(bool doorOpen)
{
    this->fillRect(0, 0, this->sceneWidth, this->sceneHeight, BACKGROUND);

    // 以下都是基準座標
    int top = FEET_Y - 26;   // 門的上緣
    int bottom = FEET_Y;     // 門的下緣
    // 門框：貼著左邊界
    this->fillBase(0, top, 2, bottom - top + 1, EXIT_PURPLE);
    this->fillBase(0, top, 6, 1, EXIT_PURPLE);
    this->fillBase(0, bottom, 6, 1, EXIT_PURPLE);
    // 門板：從側面看是梯形，開得越大越窄
    int panelWidth = doorOpen ? 3 : 6;
    for(int i = 0; i < panelWidth; i++)
    {
        int shrink = (i + 1) * (doorOpen ? 2 : 1);
        this->fillBase(2 + i, top + shrink, 1, bottom - top + 1 - shrink * 2, (i == 0) ? EXIT_PURPLE : EXIT_LIGHT);
    }
    this->fillBase(2 + panelWidth - 2, (top + bottom) / 2, 1, 1, EXIT_PURPLE);   // 門把
    if(doorOpen)
        this->fillBase(5, top + 1, 3, bottom - top - 1, "#fff4e0");   // 門口透出的光
    // 門上方往左的小箭頭
    int ay = top - 4;
    this->fillBase(3, ay, 6, 1, EXIT_PURPLE);
    this->fillBase(4, ay - 1, 1, 3, EXIT_PURPLE);
    this->fillBase(5, ay - 2, 1, 1, EXIT_PURPLE);
    this->fillBase(5, ay + 2, 1, 1, EXIT_PURPLE);
}

// imageLeft 是「整張原圖」的左邊界畫在第幾欄；角色畫在 imageLeft + offsetX（翻轉時位置也跟著翻），
// 腳底對齊 FEET_Y（imageLeft 是實際座標）。flip 為 true 時左右翻轉（面向右的圖變成面向左）
void WalkScene::drawSprite(const Sprite& sprite, int imageLeft, bool flip)
{
    int x = imageLeft + (flip ? (sprite.getFullWidth() - sprite.getOffsetX() - sprite.getCellWidth())
                              : sprite.getOffsetX());
    int feet = this->scaled(FEET_Y);
    this->fillRect(x + this->scaled(4), feet + 1, sprite.getCellWidth() - this->scaled(8), this->scaled(1), "#ead9e1");   // 腳底的影子
    int top = feet - sprite.getHeight() + 1;
    for(int j = 0; j < sprite.getHeight(); j++)
    {
        for(int i = 0; i < sprite.getWidth(); i++)
        {
            int source = flip ? (sprite.getWidth() - 1 - i) : i;
            const SpritePixel& p = sprite.getPixel(source, j);
            int px = x + i;
            int py = top + j;
            if(p.empty || px < 0 || px >= this->sceneWidth || py < 0 || py >= this->sceneHeight)
                continue;
            this->canvas[py * this->sceneWidth + px] = p;
        }
    }
}

// x 是女主角正面站立時的左邊界（實際座標）；每張圖都對齊原圖的框，換圖時才不會左右跳動
void WalkScene::drawGirl(int x, int pose, bool faceLeft)
{
    const Sprite* sprite = &this->girlStand;
    if(pose == POSE_WALK_A)
        sprite = &this->girlWalkA;
    else if(pose == POSE_WALK_B)
        sprite = &this->girlWalkB;
    // 正面站立的圖不翻轉；走路的圖是面向右畫的，往左走時才翻轉
    bool flip = faceLeft && pose != POSE_STAND;
    this->drawSprite(*sprite, x - this->girlStand.getOffsetX(), flip);
}

void WalkScene::drawBoy()
{
    this->drawSprite(this->boyStand, this->scaled(MALE_X) - this->boyStand.getOffsetX(), false);
}

// x、y 是基準座標。style：0 一般、1 發亮、2 碎裂（gap 是左右兩半分開的距離、drop 是往下掉的距離）
void WalkScene::drawHeart(int x, int y, int style, int gap, int drop)
{
    string body = "#e8608f";
    string light = "#ffc0d6";
    if(style == 1)
    {
        body = "#ff4f8b";
        light = "#ffffff";
        // 光暈與小星星
        for(int j = -1; j < HEART_H + 1; j++)
            for(int i = -1; i < HEART_W + 1; i++)
                if((i + j) % 2 == 0 && (i < 0 || i >= HEART_W || j < 0 || j >= HEART_H))
                    this->fillBase(x + i, y + j, 1, 1, "#ffd6e6");
        this->fillBase(x - 3, y + 1, 1, 1, "#fff3a8");
        this->fillBase(x + HEART_W + 2, y + 2, 1, 1, "#fff3a8");
        this->fillBase(x + 3, y - 2, 1, 1, "#fff3a8");
    }
    if(style == 2)
    {
        body = "#a9a2b3";
        light = "#d3cedb";
    }
    for(int j = 0; j < HEART_H; j++)
    {
        for(int i = 0; i < HEART_W; i++)
        {
            char c = HEART[j][i];
            if(c == '.')
                continue;
            if(style == 2 && i == CRACK[j])
                continue;   // 裂痕
            int dx = 0;
            int dy = 0;
            if(style == 2)
            {
                dx = (i < CRACK[j]) ? -gap : gap;
                dy = drop + ((i < CRACK[j]) ? 0 : drop / 2);
            }
            this->fillBase(x + i + dx, y + j + dy, 1, 1, (c == 'h') ? light : body);
        }
    }
}

void WalkScene::drawAll(int girlX, int pose, bool faceLeft, bool doorOpen, bool showGirl)
{
    this->drawBackground(doorOpen);
    this->drawBoy();
    if(showGirl)
        this->drawGirl(girlX, pose, faceLeft);
}

// =====================================================================
// 輸出
// =====================================================================

// 標題、框框和場景的每一行（場景的畫法見最上面的 USE_HALF_BLOCK）；
// 和左邊一格顏色一樣時就不再印顏色控制碼（底色大多相同，可以少印很多字，畫面大時重畫才不會卡）
vector<string> WalkScene::sceneLines() const
{
    vector<string> lines;
    string frame = rgbColor(185, 101, 138, false);
    lines.push_back(highlightText("◇ 最後的選擇"));
    string border = "";
    for(int i = 0; i < this->sceneWidth; i++)
        border += "─";
    lines.push_back(frame + "╭" + border + "╮");
    SpritePixel background = hexPixel(BACKGROUND);
    for(int row = 0; row < this->sceneHeight / 2; row++)
    {
        string line = frame + "│";
        string lastTop = "";
        string lastBottom = "";
        for(int x = 0; x < this->sceneWidth && !USE_HALF_BLOCK; x++)
        {
            // 上下兩個像素合成一格：其中一個是底色時用另一個（角色的邊緣才不會變淡），否則取平均
            SpritePixel p = this->canvas[(row * 2) * this->sceneWidth + x];
            const SpritePixel& below = this->canvas[(row * 2 + 1) * this->sceneWidth + x];
            if(p.r == background.r && p.g == background.g && p.b == background.b)
                p = below;
            else if(!(below.r == background.r && below.g == background.g && below.b == background.b))
            {
                // 兩個像素亮度差很多（眼睛、嘴巴、輪廓線）時偏向深的那個，五官才不會被平均掉
                int light1 = p.r * 3 + p.g * 6 + p.b;
                int light2 = below.r * 3 + below.g * 6 + below.b;
                int weight1 = 1;
                int weight2 = 1;
                if(light1 + 600 < light2)
                    weight1 = 2;
                if(light2 + 600 < light1)
                    weight2 = 2;
                p.r = (p.r * weight1 + below.r * weight2) / (weight1 + weight2);
                p.g = (p.g * weight1 + below.g * weight2) / (weight1 + weight2);
                p.b = (p.b * weight1 + below.b * weight2) / (weight1 + weight2);
            }
            string color = colorOf(p, true);
            if(color != lastBottom)
                line += color;
            line += " ";
            lastBottom = color;
        }
        for(int x = 0; x < this->sceneWidth && USE_HALF_BLOCK; x++)
        {
            string top = colorOf(this->canvas[(row * 2) * this->sceneWidth + x], false);
            string bottom = colorOf(this->canvas[(row * 2 + 1) * this->sceneWidth + x], true);
            if(top != lastTop)
                line += top;
            if(bottom != lastBottom)
                line += bottom;
            line += "▀";
            lastTop = top;
            lastBottom = bottom;
        }
        // 框線要用底色當背景，所以先恢復成一般文字顏色再畫
        line += mutedText("") + frame + "│";
        lines.push_back(line);
    }
    lines.push_back(frame + "╰" + border + "╯");
    return lines;
}

void WalkScene::present(const vector<string>& footer) const
{
    vector<string> lines = this->sceneLines();
    for(int i = 0; i < static_cast<int>(footer.size()); i++)
        lines.push_back(footer[i]);
    drawLiveScreen(lines);
}

// =====================================================================
// 進行
// =====================================================================

bool WalkScene::chooseByText() noexcept(false)
{
    printSection("最後的選擇");
    printText("醉月湖畔，" + this->leadName + " 就在不遠處。左邊是離開的路，右邊是他。");
    printBlankLine();
    printOption(1, "轉身走向出口，離開這裡");
    printOption(2, "走向 " + this->leadName + "，說出心意");
    printBlankLine();
    return readNumber("你的選擇：", 1, 2) == 2;
}

bool WalkScene::play(bool reachHE) noexcept(false)
{
    // 不能即時操作（例如用檔案餵輸入測試）時，改成文字選擇
    if(!canUseLiveScreen())
        return this->chooseByText() && reachHE;

    beginLiveScreen();
    bool useText = false;
    bool happy = false;
    try
    {
        int girlX = -1;           // 女主角正面站立時的左邊界（實際座標）；-1 表示還沒決定
        int pose = POSE_STAND;
        int steps = 0;            // 連續走了幾步（決定現在是哪一張走路的圖）
        bool faceLeft = false;
        int lastColumns = 0;
        int lastRows = 0;
        bool fits = false;
        bool changed = true;      // 畫面有沒有變（沒變就不重畫，省得一直印一樣的東西）

        while(true)
        {
            // 視窗大小改變時，重新決定場景大小（女主角照比例移到新的位置）
            int columns = 0;
            int rows = 0;
            getScreenSize(columns, rows);
            if(columns != lastColumns || rows != lastRows)
            {
                lastColumns = columns;
                lastRows = rows;
                int oldHeight = this->sceneHeight;
                fits = this->layout(columns, rows);
                changed = true;
                if(fits && girlX >= 0 && oldHeight > 0)
                    girlX = girlX * this->sceneHeight / oldHeight;
            }
            // 視窗太小：請玩家放大，或按 Enter 改用文字選擇
            if(!fits)
            {
                int needColumns = BASE_W + EXTRA_COLUMNS;
                int needRows = BASE_H / 2 + EXTRA_ROWS;
                vector<string> note;
                note.push_back(highlightText("◇ 最後的選擇"));
                note.push_back("");
                note.push_back("視窗太小了，請把終端機視窗放大（建議全螢幕），至少要 " + to_string(needColumns) + " 欄 × "
                               + to_string(needRows) + " 行（目前 " + to_string(columns) + " × " + to_string(rows) + "）。");
                note.push_back(mutedText("或按 Enter 改用文字選擇。"));
                drawLiveScreen(note);
                LiveInput input = readLiveInput(300);
                if(input.key == LIVE_ENTER)
                {
                    useText = true;
                    break;
                }
                continue;
            }

            int maleX = this->scaled(MALE_X);
            int maxX = maleX - this->girlStand.getCellWidth();
            if(girlX < 0)
                girlX = (this->scaled(DOOR_X) + maxX) / 2;   // 一開始站在中間
            if(girlX > maxX)
                girlX = maxX;

            // 女主角站在哪裡：門口、男主角身邊、或中間；在門口或他身邊時出現愛心
            bool atDoor = girlX <= this->scaled(DOOR_X);
            bool atHim = girlX >= maxX - this->scaled(STEP);
            int heartX = atDoor ? HEART_AT_DOOR : HEART_AT_HIM;   // 基準座標

            if(changed)
            {
                this->drawAll(girlX, pose, faceLeft, false, true);
                if(atDoor)
                    this->drawHeart(heartX, HEART_Y, 2, 0, 0);   // 門口：已經裂開的愛心
                if(atHim)
                    this->drawHeart(heartX, HEART_Y, 0, 0, 0);   // 他身邊：完整的愛心（點了才知道結果）

                vector<string> footer;
                footer.push_back("");
                if(atDoor)
                    footer.push_back(mutedText("走到門口了……  點擊裂開的愛心（或按 Enter）轉身離開"));
                else if(atHim)
                    footer.push_back(accentText("走到 " + this->leadName + " 身邊了  點擊愛心（或按 Enter）說出心意"));
                else
                    footer.push_back("← → 移動　往左走向出口離開，往右走向 " + this->leadName);
                this->present(footer);
                changed = false;
            }

            // 正在走路時，若 IDLE_MS 內沒有再按鍵，則停下來換回正面
            // 沒在走路時每 0.3 秒檢查一次視窗大小有沒有改變
            LiveInput input = readLiveInput(pose == POSE_STAND ? 300 : IDLE_MS);
            if(input.key == LIVE_NONE && pose == POSE_STAND)
                continue;
            if(input.key == LIVE_NONE)
            {
                changed = true;
                pose = POSE_STAND;
                steps = 0;
                continue;
            }

            if(input.key == LIVE_LEFT || input.key == LIVE_RIGHT)
            {
                // 走路的圖每 3 步換一次（A、B 輪流）；按住方向鍵時按鍵來得很快，每步都換會閃得太快
                pose = ((steps / 3) % 2 == 0) ? POSE_WALK_A : POSE_WALK_B;
                steps++;
                faceLeft = (input.key == LIVE_LEFT);
                changed = true;
                girlX = girlX + (faceLeft ? -this->scaled(STEP) : this->scaled(STEP));
                if(girlX < this->scaled(GIRL_MIN_X))
                    girlX = this->scaled(GIRL_MIN_X);
                if(girlX > maxX)
                    girlX = maxX;
                continue;
            }

            // 在門口或他身邊時，按 Enter 或點到愛心就觸發
            bool trigger = false;
            if((atDoor || atHim) && input.key == LIVE_ENTER)
                trigger = true;
            if((atDoor || atHim) && input.key == LIVE_CLICK)
            {
                int x = input.column - SCENE_LEFT;
                int row = input.row - SCENE_TOP;
                if(x >= this->scaled(heartX - 1) && x <= this->scaled(heartX + HEART_W + 1)
                   && row >= this->scaled(HEART_Y) / 2 && row <= this->scaled(HEART_Y + HEART_H) / 2)
                    trigger = true;
            }
            if(!trigger)
                continue;

            // 結局動畫
            happy = atHim && reachHE;
            string result = "";
            if(happy)
            {
                // 愛心一閃一閃發亮
                for(int frame = 0; frame < 6; frame++)
                {
                    this->drawAll(girlX, POSE_STAND, false, false, true);
                    this->drawHeart(heartX, HEART_Y, (frame % 2 == 0) ? 1 : 0, 0, 0);
                    this->present(vector<string>(1, ""));
                    pauseScreen(220);
                }
                this->drawAll(girlX, POSE_STAND, false, false, true);
                this->drawHeart(heartX, HEART_Y, 1, 0, 0);
                result = accentText("♥ 愛心亮了起來。");
            }
            else
            {
                // 愛心先裂開，再分成兩半往下掉；在門口時女主角推門離開
                for(int frame = 0; frame < 7; frame++)
                {
                    bool gone = atDoor && frame >= 3;
                    this->drawAll(girlX, POSE_STAND, false, gone, !gone);
                    this->drawHeart(heartX, HEART_Y, 2, frame / 2, frame * 2);
                    this->present(vector<string>(1, ""));
                    pauseScreen(200);
                }
                this->drawAll(girlX, POSE_STAND, false, atDoor, !atDoor);
                if(atDoor)
                    result = mutedText("你推開門，離開了這裡……");
                else
                    result = mutedText("愛心碎掉了……");
            }
            vector<string> footer2;
            footer2.push_back("");
            footer2.push_back(result);
            footer2.push_back("");
            footer2.push_back(mutedText("按任意鍵繼續 ▼"));
            this->present(footer2);
            LiveInput next = readLiveInput(100000);
            while(next.key == LIVE_NONE)
                next = readLiveInput(100000);
            break;
        }
    }
    catch(...)
    {
        // 不管發生什麼事，都要先恢復終端機設定再把例外丟出去
        endLiveScreen();
        throw;
    }
    endLiveScreen();

    if(useText)
        return this->chooseByText() && reachHE;
    return happy;
}
