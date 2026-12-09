#include <cstdlib>   // atoi()
#include <fstream>
#include <stdexcept>
#include "Sprite.h"
using namespace std;

Sprite::Sprite() : width(0), height(0), cellWidth(0), offsetX(0), fullWidth(0), sourceHeight(0)
{
}

// 讀 PPM 檔頭的下一個數字或文字（# 開頭到行尾是註解，要跳過）
static string nextToken(ifstream& file)
{
    string token;
    while(file >> token)
    {
        if(token[0] != '#')
            return token;
        string rest;
        getline(file, rest);
    }
    return "";
}

// 第 (x, y) 個像素是不是角色的一部分（超出範圍算透明）
static bool isSolid(const vector<SpritePixel>& pixels, int width, int height, int x, int y)
{
    if(x < 0 || x >= width || y < 0 || y >= height)
        return false;
    return !pixels[y * width + x].empty;
}

// 縮小後整理邊緣：
//   1. 上下左右只有 0～1 個鄰居的像素是凸出去的雜點（頭髮尖、半透明柔邊留下的），把它清掉；做兩次
//   2. 沿著外輪廓（旁邊是透明的像素）把顏色加深，畫出一圈乾淨的輪廓線，像一般的像素畫
static void cleanEdges(vector<SpritePixel>& pixels, int width, int height)
{
    const int DX[4] = {1, -1, 0, 0};
    const int DY[4] = {0, 0, 1, -1};
    for(int pass = 0; pass < 2; pass++)
    {
        vector<SpritePixel> before = pixels;
        for(int y = 0; y < height; y++)
        {
            for(int x = 0; x < width; x++)
            {
                if(!isSolid(before, width, height, x, y))
                    continue;
                int neighbors = 0;
                for(int k = 0; k < 4; k++)
                {
                    if(isSolid(before, width, height, x + DX[k], y + DY[k]))
                        neighbors++;
                }
                if(neighbors <= 1)
                    pixels[y * width + x].empty = true;
            }
        }
    }

    vector<SpritePixel> before = pixels;
    for(int y = 0; y < height; y++)
    {
        for(int x = 0; x < width; x++)
        {
            if(!isSolid(before, width, height, x, y))
                continue;
            bool edge = false;
            for(int k = 0; k < 4; k++)
            {
                if(!isSolid(before, width, height, x + DX[k], y + DY[k]))
                    edge = true;
            }
            if(edge)
            {
                // 加深成原本顏色的 6 成，保留色相（頭髮的輪廓是深棕、衣服的輪廓是深藍）
                SpritePixel& p = pixels[y * width + x];
                p.r = p.r * 6 / 10;
                p.g = p.g * 6 / 10;
                p.b = p.b * 6 / 10;
            }
        }
    }
}

void Sprite::load(const string& path, int targetHeight, int referenceHeight) noexcept(false)
{
    ifstream file(path.c_str(), ios::binary);
    if(!file)
        throw runtime_error("找不到圖檔 " + path);
    string magic = nextToken(file);
    int imageWidth = atoi(nextToken(file).c_str());
    int imageHeight = atoi(nextToken(file).c_str());
    int maxValue = atoi(nextToken(file).c_str());
    if((magic != "P3" && magic != "P6") || imageWidth <= 0 || imageHeight <= 0 || maxValue != 255)
        throw runtime_error(path + " 不是 PPM 圖檔（要 P3 或 P6、每個顏色 0~255）");

    // 讀出原圖每個像素
    vector<SpritePixel> original(imageWidth * imageHeight);
    if(magic == "P6")
    {
        // P6：檔頭後面固定一個空白字元，接著是二進位的 r g b（一次讀完比較快）
        file.get();
        vector<char> bytes(imageWidth * imageHeight * 3);
        if(!file.read(&bytes[0], bytes.size()))
            throw runtime_error(path + " 的像素數量不夠");
        for(int i = 0; i < imageWidth * imageHeight; i++)
        {
            original[i].r = static_cast<unsigned char>(bytes[i * 3]);
            original[i].g = static_cast<unsigned char>(bytes[i * 3 + 1]);
            original[i].b = static_cast<unsigned char>(bytes[i * 3 + 2]);
        }
    }
    else
    {
        for(int i = 0; i < imageWidth * imageHeight; i++)
        {
            if(!(file >> original[i].r >> original[i].g >> original[i].b))
                throw runtime_error(path + " 的像素數量不夠");
        }
    }

    // 左上角的顏色當成透明；同時找出不透明像素的範圍（上下左右）
    SpritePixel key = original[0];
    int left = imageWidth;
    int right = -1;
    int top = imageHeight;
    int bottom = -1;
    for(int j = 0; j < imageHeight; j++)
    {
        for(int i = 0; i < imageWidth; i++)
        {
            SpritePixel& p = original[j * imageWidth + i];
            p.empty = (p.r == key.r && p.g == key.g && p.b == key.b);
            if(p.empty)
                continue;
            if(i < left) left = i;
            if(i > right) right = i;
            if(j < top) top = j;
            if(j > bottom) bottom = j;
        }
    }
    if(right < 0)
        throw runtime_error(path + " 整張圖都是透明的");
    int cutWidth = right - left + 1;
    int cutHeight = bottom - top + 1;

    // 縮小比例：原圖 referenceHeight 像素 → targetHeight 像素
    this->sourceHeight = cutHeight;
    if(referenceHeight <= 0)
        referenceHeight = cutHeight;
    this->height = cutHeight * targetHeight / referenceHeight;
    this->cellWidth = cutWidth * targetHeight / referenceHeight;
    if(this->height < 1 || this->cellWidth < 1)
        throw runtime_error(path + " 的角色太小了");
    this->width = this->cellWidth;
    this->offsetX = left * targetHeight / referenceHeight;
    this->fullWidth = imageWidth * targetHeight / referenceHeight;

    // 新圖的每一格對應原圖的一塊範圍。一般取範圍中不透明像素的平均顏色；
    // 若範圍裡有明顯比平均深的像素（眼睛、嘴巴、輪廓線），就改成「深色 2 份＋平均 1 份」，
    // 五官才不會被膚色平均掉。範圍裡一半以上是透明的話，這一格就是透明
    this->pixels.clear();
    for(int y = 0; y < this->height; y++)
    {
        for(int x = 0; x < this->width; x++)
        {
            int x0 = left + x * cutWidth / this->width;
            int x1 = left + (x + 1) * cutWidth / this->width;
            int y0 = top + y * cutHeight / this->height;
            int y1 = top + (y + 1) * cutHeight / this->height;
            long r = 0;
            long g = 0;
            long b = 0;
            int solid = 0;
            int total = 0;
            SpritePixel dark = key;
            int darkLight = 256 * 10;   // 最深像素的亮度（r*3 + g*6 + b，數字越小越深）
            for(int j = y0; j < y1; j++)
            {
                for(int i = x0; i < x1; i++)
                {
                    total++;
                    const SpritePixel& p = original[j * imageWidth + i];
                    if(p.empty)
                        continue;
                    r += p.r;
                    g += p.g;
                    b += p.b;
                    solid++;
                    int light = p.r * 3 + p.g * 6 + p.b;
                    if(light < darkLight)
                    {
                        darkLight = light;
                        dark = p;
                    }
                }
            }
            SpritePixel cell;
            cell.empty = (solid == 0 || solid * 10 < total * 6);   // 不到 6 成是角色的邊緣格當成透明，邊緣比較俐落
            cell.r = (solid > 0) ? static_cast<int>(r / solid) : 0;
            cell.g = (solid > 0) ? static_cast<int>(g / solid) : 0;
            cell.b = (solid > 0) ? static_cast<int>(b / solid) : 0;
            int averageLight = cell.r * 3 + cell.g * 6 + cell.b;
            if(solid > 0 && averageLight - darkLight > 600)
            {
                cell.r = (dark.r * 2 + cell.r) / 3;
                cell.g = (dark.g * 2 + cell.g) / 3;
                cell.b = (dark.b * 2 + cell.b) / 3;
            }
            this->pixels.push_back(cell);
        }
    }
    cleanEdges(this->pixels, this->width, this->height);
}

int Sprite::getWidth() const
{
    return this->width;
}

int Sprite::getHeight() const
{
    return this->height;
}

int Sprite::getCellWidth() const
{
    return this->cellWidth;
}

int Sprite::getOffsetX() const
{
    return this->offsetX;
}

int Sprite::getFullWidth() const
{
    return this->fullWidth;
}

int Sprite::getSourceHeight() const
{
    return this->sourceHeight;
}

const SpritePixel& Sprite::getPixel(int column, int row) const
{
    return this->pixels[row * this->width + column];
}
