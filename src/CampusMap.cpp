#include <cstdlib>   // strtol()
#include <cmath>     // floor()
#include "CampusMap.h"
#include "ConsoleUI.h"
using namespace std;

// 地圖上固定使用的顏色
const string GRASS = "#9fd16f";
const string GRASS_DARK = "#91c763";
const string PATH = "#efe2c6";
const string PATH_EDGE = "#d9c8a3";
const string ASPHALT = "#9d9aa6";
const string ROAD_LINE = "#efe9d8";
const string SHADOW = "#7fb255";
const string TREE = "#4f9f46";
const string TREE_LIGHT = "#72c25e";
const string TRUNK = "#8a6a3c";
const string PALM_LEAF = "#3f9a4a";
const string PALM_LEAF_LIGHT = "#62b85a";
const string WINDOW = "#5a6b8c";
const string DOOR = "#6e4a3a";

// 把 "#rrggbb" 換成 Pixel
static Pixel hexToPixel(const string& color)
{
    long value = strtol(color.substr(1).c_str(), nullptr, 16);
    Pixel p;
    p.r = (value >> 16) & 255;
    p.g = (value >> 8) & 255;
    p.b = value & 255;
    return p;
}

// 灰階：先算出亮度，再往淺灰色靠一半，未開放的地點看起來就是「褪色」的
static Pixel toGrey(const Pixel& p)
{
    double light = 0.3 * p.r + 0.59 * p.g + 0.11 * p.b;
    int v = static_cast<int>(light * 0.5 + 205 * 0.5 + 0.5);
    Pixel grey;
    grey.r = v;
    grey.g = v;
    grey.b = v;
    return grey;
}

// =====================================================================
// 畫圖的小工具
// =====================================================================

void CampusMap::setPixel(int x, int y, const string& color)
{
    // 超出地圖的部分不畫
    if(x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT)
        return;
    Pixel p = hexToPixel(color);
    if(this->greyMode)
        p = toGrey(p);
    this->pixels[y * WIDTH + x] = p;
}

void CampusMap::fillRect(int x, int y, int w, int h, const string& color)
{
    for(int j = y; j < y + h; j++)
        for(int i = x; i < x + w; i++)
            this->setPixel(i, j, color);
}

// 實心橢圓：中心 (cx, cy)，水平半徑 rx、垂直半徑 ry
void CampusMap::fillEllipse(double cx, double cy, double rx, double ry, const string& color)
{
    for(int y = static_cast<int>(floor(cy - ry)); y <= cy + ry; y++)
    {
        for(int x = static_cast<int>(floor(cx - rx)); x <= cx + rx; x++)
        {
            double dx = (x - cx) / rx;
            double dy = (y - cy) / ry;
            if(dx * dx + dy * dy <= 1)
                this->setPixel(x, y, color);
        }
    }
}

// =====================================================================
// 背景：草地、十字路、椰林大道、校門、椰子樹、傅鐘、樹
// =====================================================================

void CampusMap::drawTree(int x, int y)
{
    this->fillEllipse(x, y + 1, 2.2, 1.6, SHADOW);
    this->fillEllipse(x, y, 2.2, 2, TREE);
    this->setPixel(x - 1, y - 1, TREE_LIGHT);
    this->setPixel(x, y - 1, TREE_LIGHT);
}

void CampusMap::drawPalm(int x, int y)
{
    this->setPixel(x, y, TRUNK);
    this->setPixel(x, y + 1, TRUNK);
    this->setPixel(x - 1, y - 1, PALM_LEAF);
    this->setPixel(x + 1, y - 1, PALM_LEAF);
    this->setPixel(x, y - 1, PALM_LEAF_LIGHT);
    this->setPixel(x - 2, y, PALM_LEAF);
    this->setPixel(x + 2, y, PALM_LEAF);
}

void CampusMap::drawBackground()
{
    // 草地：每隔幾格點一個深一點的綠，看起來比較有質感
    for(int y = 0; y < HEIGHT; y++)
        for(int x = 0; x < WIDTH; x++)
            this->setPixel(x, y, ((x * 7 + y * 13) % 5 == 0) ? GRASS_DARK : GRASS);

    this->fillRect(0, 34, WIDTH, 2, PATH);         // 橫向的路
    this->fillRect(0, 36, WIDTH, 1, PATH_EDGE);
    this->fillRect(38, 13, 8, 39, PATH);           // 椰林大道
    this->fillRect(37, 13, 1, 39, PATH_EDGE);
    this->fillRect(46, 13, 1, 39, PATH_EDGE);
    this->fillRect(0, 52, WIDTH, 4, ASPHALT);      // 最下面的羅斯福路
    for(int x = 1; x < WIDTH; x += 6)
        this->fillRect(x, 54, 3, 1, ROAD_LINE);
    this->fillRect(36, 49, 2, 3, "#b9aa92");       // 校門
    this->fillRect(46, 49, 2, 3, "#b9aa92");

    // 椰林大道兩旁的椰子樹（中間十字路口那段不種）
    for(int y = 15; y < 50; y += 4)
    {
        if(y > 31 && y < 38)
            continue;
        this->drawPalm(35, y);
        this->drawPalm(48, y);
    }

    this->fillRect(49, 29, 2, 4, "#c9b98a");       // 傅鐘
    this->fillRect(49, 28, 2, 1, "#8e3f33");

    const int TREE_COUNT = 16;
    const int trees[TREE_COUNT][2] = {{24, 8}, {27, 14}, {23, 22}, {28, 27}, {55, 16}, {54, 24},
                                      {24, 47}, {30, 48}, {52, 41}, {55, 47}, {3, 30}, {21, 31},
                                      {80, 25}, {3, 16}, {82, 32}, {56, 5}};
    for(int i = 0; i < TREE_COUNT; i++)
        this->drawTree(trees[i][0], trees[i][1]);
}

// =====================================================================
// 地點圖示：(x, y) 是圖示範圍的左上角
// =====================================================================

void CampusMap::drawBuilding(int x, int y, int w, int h, const string& wall, const string& roof)
{
    this->fillRect(x + 1, y + h, w, 1, SHADOW);     // 影子
    this->fillRect(x, y, w, 2, roof);               // 屋頂
    this->fillRect(x, y + 2, w, h - 2, wall);       // 牆
    for(int i = x + 1; i < x + w - 1; i += 3)       // 窗戶
        for(int j = y + 3; j < y + h - 2; j += 2)
            this->setPixel(i, j, WINDOW);
    this->fillRect(x + w / 2 - 1, y + h - 2, 2, 2, DOOR);
}

void CampusMap::drawLibrary(int x, int y)
{
    this->fillRect(x + 1, y + 9, 21, 1, SHADOW);
    this->fillRect(x, y + 2, 22, 7, "#e6c58e");
    this->fillRect(x, y + 2, 22, 1, "#9c5a3c");
    this->fillRect(x + 8, y, 6, 2, "#9c5a3c");      // 中間的塔
    this->fillRect(x + 9, y - 1, 4, 1, "#c9844e");
    for(int i = x + 2; i < x + 21; i += 2)          // 柱子
        this->fillRect(i, y + 4, 1, 4, "#c9a670");
    this->fillRect(x + 9, y + 5, 4, 4, DOOR);
    this->setPixel(x + 10, y + 1, "#f4e3b6");
    this->setPixel(x + 11, y + 1, "#f4e3b6");
}

void CampusMap::drawSteps(int x, int y)
{
    this->fillRect(x + 2, y, 16, 1, "#ece5d6");
    this->fillRect(x + 1, y + 1, 18, 1, "#ddd2bf");
}

void CampusMap::drawLake(int x, int y)
{
    double cx = x + 11;
    double cy = y + 6;
    this->fillEllipse(cx, cy, 11.5, 6.5, "#d8cc9c");   // 湖岸
    this->fillEllipse(cx, cy, 10.5, 5.6, "#5bb3e4");   // 湖水
    const int SPARKLE_COUNT = 6;
    const int sparkles[SPARKLE_COUNT][2] = {{-6, -2}, {-4, 2}, {2, -3}, {5, 1}, {0, 3}, {7, -1}};
    for(int i = 0; i < SPARKLE_COUNT; i++)
    {
        this->setPixel(cx + sparkles[i][0], cy + sparkles[i][1], "#a3dcf6");
        this->setPixel(cx + sparkles[i][0] + 1, cy + sparkles[i][1], "#a3dcf6");
    }
    this->fillRect(x + 2, y + 2, 5, 1, "#6b3a2e");     // 湖心亭
    this->fillRect(x + 3, y + 3, 3, 2, "#c3483a");
    this->setPixel(x + 21, y + 10, "#f2f0e6");         // 小鴨
    this->setPixel(x + 22, y + 10, "#e8b44a");
}

void CampusMap::drawLawn(int x, int y)
{
    this->fillRect(x, y + 6, 21, 5, "#bfe58f");
    const int FLOWER_COUNT = 6;
    const int flowers[FLOWER_COUNT][2] = {{2, 7}, {6, 9}, {11, 7}, {15, 9}, {19, 8}, {8, 7}};
    const string flowerColors[3] = {"#f3a6c3", "#fff1a8", "#ffffff"};
    for(int i = 0; i < FLOWER_COUNT; i++)
    {
        int fx = x + flowers[i][0];
        int fy = y + flowers[i][1];
        this->setPixel(fx, fy, flowerColors[(fx + fy) % 3]);
    }
    this->drawBuilding(x + 4, y, 13, 6, "#c8745a", "#7e3a30");
}

void CampusMap::drawField(int x, int y)
{
    double cx = x + 12;
    double cy = y + 6;
    this->fillEllipse(cx, cy, 12.5, 6.6, "#d9644a");   // 跑道
    this->fillEllipse(cx, cy, 10.8, 5.4, "#f6e8dc");   // 白線
    this->fillEllipse(cx, cy, 10.2, 5, "#d9644a");
    this->fillEllipse(cx, cy, 9, 4, "#7fc75c");        // 草皮
    this->fillRect(x + 7, y + 6, 10, 1, "#a6db84");
}

void CampusMap::drawShop(int x, int y)
{
    this->fillRect(x + 1, y + 6, 11, 1, SHADOW);
    this->fillRect(x, y + 2, 11, 4, "#f3e6cf");
    for(int i = x; i < x + 11; i++)                    // 紅白條紋的遮雨棚
        this->setPixel(i, y + 1, (i % 2 == 1) ? "#d64545" : "#ffffff");
    this->fillRect(x, y, 11, 1, "#7a3b2e");
    this->fillRect(x + 2, y + 3, 3, 2, WINDOW);
    this->fillRect(x + 7, y + 3, 2, 3, DOOR);
}

void CampusMap::drawLandmark(const Landmark& mark)
{
    this->greyMode = (mark.state == MAP_LOCKED);
    if(mark.icon == "building")
        this->drawBuilding(mark.x, mark.y, mark.width, mark.height, mark.wall, mark.roof);
    else if(mark.icon == "library")
        this->drawLibrary(mark.x, mark.y);
    else if(mark.icon == "steps")
        this->drawSteps(mark.x, mark.y);
    else if(mark.icon == "lake")
        this->drawLake(mark.x, mark.y);
    else if(mark.icon == "lawn")
        this->drawLawn(mark.x, mark.y);
    else if(mark.icon == "field")
        this->drawField(mark.x, mark.y);
    else if(mark.icon == "shop")
        this->drawShop(mark.x, mark.y);
    this->greyMode = false;
}

// =====================================================================
// 對外的函式
// =====================================================================

CampusMap::CampusMap() : greyMode(false)
{
    Pixel empty;
    empty.r = 0;
    empty.g = 0;
    empty.b = 0;
    this->pixels = vector<Pixel>(WIDTH * HEIGHT, empty);
    this->drawBackground();
}

void CampusMap::addLandmark(const Location& place, LandmarkState state, bool goal)
{
    if(!place.hasMapIcon())
        return;

    Landmark mark;
    mark.locationId = place.getId();
    mark.name = place.getName();
    mark.icon = place.getMapIcon();
    mark.x = place.getMapX();
    mark.y = place.getMapY();
    mark.wall = place.getMapColor();
    mark.roof = place.getMapRoof();
    mark.state = state;
    mark.goal = goal;

    // 每種圖示的範圍大小（建築物由資料決定）
    mark.width = place.getMapWidth();
    mark.height = place.getMapHeight();
    if(mark.icon == "library")      { mark.width = 22; mark.height = 9; }
    else if(mark.icon == "steps")   { mark.width = 20; mark.height = 2; }
    else if(mark.icon == "lake")    { mark.width = 23; mark.height = 13; }
    else if(mark.icon == "lawn")    { mark.width = 21; mark.height = 11; }
    else if(mark.icon == "field")   { mark.width = 25; mark.height = 13; }
    else if(mark.icon == "shop")    { mark.width = 11; mark.height = 6; }

    // 若同一個位置已經有地點，則只留下狀態比較重要的那個（NEW > 可前往 > 已通關 > 未開放）
    for(int i = 0; i < static_cast<int>(this->landmarks.size()); i++)
    {
        Landmark& old = this->landmarks[i];
        if(old.icon == mark.icon && old.x == mark.x && old.y == mark.y)
        {
            // 若其中一個是最終地點，則留下來的那個也要標 ★
            bool anyGoal = old.goal || mark.goal;
            if(mark.state > old.state)
                old = mark;
            old.goal = anyGoal;
            return;
        }
    }
    this->landmarks.push_back(mark);
}

string CampusMap::labelText(const Landmark& mark) const
{
    // ★ 代表最終地點、◎ 代表已通關、NEW 代表現在可以前往
    string text = mark.name;
    if(mark.state == MAP_DONE)
        text = "◎ " + text;
    if(mark.goal)
        text = "★ " + text;
    if(mark.state == MAP_OPEN || mark.state == MAP_NEW)
        text = text + " NEW";
    return text;
}

// 標籤預設放在圖示正下方並置中；總圖放上方、階梯放右邊、操場放在跑道中間
void CampusMap::labelPosition(const Landmark& mark, int& column, int& row) const
{
    int width = displayWidth(this->labelText(mark));
    column = mark.x + (mark.width - width) / 2;
    row = (mark.y + mark.height + 1) / 2;
    if(mark.icon == "library")
        row = mark.y / 2 - 1;
    else if(mark.icon == "steps")
    {
        column = mark.x + mark.width + 1;
        row = (mark.y + mark.height - 1) / 2;
    }
    else if(mark.icon == "field")
        row = (mark.y + mark.height / 2) / 2;

    // 不要超出地圖
    if(column + width > WIDTH)
        column = WIDTH - width;
    if(column < 0)
        column = 0;
    if(row < 0)
        row = 0;
    if(row >= HEIGHT / 2)
        row = HEIGHT / 2 - 1;
}

vector<string> CampusMap::render()
{
    // 先畫未開放的，再畫已通關、可前往、NEW，重要的地點才不會被蓋住
    for(int s = MAP_LOCKED; s <= MAP_NEW; s++)
        for(int i = 0; i < static_cast<int>(this->landmarks.size()); i++)
            if(this->landmarks[i].state == s)
                this->drawLandmark(this->landmarks[i]);

    // 標籤的顏色：背景、文字
    // 順序和 LandmarkState 一樣：未開放、已通關、可前往、最終地點開放
    const string labelBack[4] = {"#e1dde3", "#f1e9f2", "#b5507f", "#b5507f"};
    const string labelFore[4] = {"#9a95a0", "#6b5f78", "#ffffff", "#ffffff"};

    vector<string> lines;
    for(int row = 0; row < HEIGHT / 2; row++)
    {
        // 這一行每一格要畫的字、文字顏色、背景色（預設是 ▀：上半格是上面的像素，下半格是下面的像素）
        vector<string> text(WIDTH, "▀");
        vector<Pixel> fore(WIDTH);
        vector<Pixel> back(WIDTH);
        vector<bool> bold(WIDTH, false);
        for(int x = 0; x < WIDTH; x++)
        {
            fore[x] = this->pixels[(row * 2) * WIDTH + x];
            back[x] = this->pixels[(row * 2 + 1) * WIDTH + x];
        }

        // 把落在這一行的標籤蓋上去（中文字佔 2 格，第 2 格留空字串表示跳過）
        for(int i = 0; i < static_cast<int>(this->landmarks.size()); i++)
        {
            const Landmark& mark = this->landmarks[i];
            int column = 0;
            int labelRow = 0;
            this->labelPosition(mark, column, labelRow);
            if(labelRow != row)
                continue;
            string label = this->labelText(mark);
            size_t pos = 0;
            while(pos < label.length())
            {
                // 依照 UTF-8 第一個位元組判斷這個字佔幾個位元組
                unsigned char c = label[pos];
                int bytes = 1;
                if(c >= 0xF0)
                    bytes = 4;
                else if(c >= 0xE0)
                    bytes = 3;
                else if(c >= 0xC0)
                    bytes = 2;
                string piece = label.substr(pos, bytes);
                pos = pos + bytes;
                int w = displayWidth(piece);
                if(column + w > WIDTH)
                    break;
                text[column] = piece;
                fore[column] = hexToPixel(labelFore[mark.state]);
                back[column] = hexToPixel(labelBack[mark.state]);
                bold[column] = (mark.state == MAP_OPEN || mark.state == MAP_NEW);
                if(w == 2)
                    text[column + 1] = "";
                column = column + w;
            }
        }

        // 組成一行文字：顏色和上一格一樣時就不重複輸出控制碼，畫面輸出量會小很多
        string line = "";
        string lastFore = "";
        string lastBack = "";
        bool lastBold = false;
        for(int x = 0; x < WIDTH; x++)
        {
            if(text[x] == "")
                continue;
            string f = rgbColor(fore[x].r, fore[x].g, fore[x].b, false);
            string b = rgbColor(back[x].r, back[x].g, back[x].b, true);
            if(bold[x] != lastBold)
            {
                line = line + (bold[x] ? "\033[1m" : "\033[22m");
                lastBold = bold[x];
            }
            if(f != lastFore)
                line = line + f;
            if(b != lastBack)
                line = line + b;
            lastFore = f;
            lastBack = b;
            line = line + text[x];
        }
        if(lastBold)
            line = line + "\033[22m";
        lines.push_back(line);
    }

    // 最後一行是圖例
    lines.push_back(rgbColor(181, 80, 127, false) + "\033[1mNEW\033[22m 可前往    "
                    + rgbColor(107, 95, 120, false) + "◎ 已通關    "
                    + rgbColor(176, 47, 108, false) + "★ 最終地點    "
                    + rgbColor(168, 164, 171, false) + "灰色 未開放");
    return lines;
}

int CampusMap::locationAt(int column, int row) const
{
    // 從最上層（最後畫的）開始找：先看標籤，再看圖示範圍（往外多算 1 格，比較好點）
    for(int s = MAP_NEW; s >= MAP_LOCKED; s--)
    {
        for(int i = static_cast<int>(this->landmarks.size()) - 1; i >= 0; i--)
        {
            const Landmark& mark = this->landmarks[i];
            if(mark.state != s)
                continue;
            int labelColumn = 0;
            int labelRow = 0;
            this->labelPosition(mark, labelColumn, labelRow);
            int labelWidth = displayWidth(this->labelText(mark));
            if(row == labelRow && column >= labelColumn && column < labelColumn + labelWidth)
                return mark.locationId;
            // 一行有上下兩個像素，只要其中一個在範圍內就算點到
            int top = row * 2;
            bool insideX = column >= mark.x - 1 && column < mark.x + mark.width + 1;
            bool insideY = top + 1 >= mark.y - 1 && top < mark.y + mark.height + 1;
            if(insideX && insideY)
                return mark.locationId;
        }
    }
    return -1;
}
