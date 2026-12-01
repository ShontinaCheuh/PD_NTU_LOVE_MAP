#include <fstream>
#include <stdexcept>
#include "DataLoader.h"
#include "Config.h"
using namespace std;

// 去掉字串頭尾的空白、Tab 和 '\r'
string trim(const string& text)
{
    int start = 0;
    int end = static_cast<int>(text.length()) - 1;

    // 若開頭是空白類字元，則往後跳過
    while(start <= end && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r'))
        start++;
    // 若結尾是空白類字元，則往前跳過
    while(end >= start && (text[end] == ' ' || text[end] == '\t' || text[end] == '\r'))
        end--;

    return text.substr(start, end - start + 1);
}

DataRecord::DataRecord(const string& file, int idx) : fileName(file), index(idx)
{
}

int DataRecord::findKey(const string& key) const
{
    for(int i = 0; i < static_cast<int>(this->keys.size()); i++)
    {
        if(this->keys[i] == key)
            return i;
    }
    return -1;
}

void DataRecord::add(const string& key, const string& value)
{
    int i = this->findKey(key);
    // 若這個欄位已經出現過，則把新內容接在下一行（讓長篇文字可以分很多行寫）
    if(i != -1)
        this->values[i] = this->values[i] + "\n" + value;
    else
    {
        this->keys.push_back(key);
        this->values.push_back(value);
    }
}

bool DataRecord::isEmpty() const
{
    return this->keys.size() == 0;
}

bool DataRecord::hasKey(const string& key) const
{
    return this->findKey(key) != -1;
}

string DataRecord::getValue(const string& key) const
{
    int i = this->findKey(key);
    if(i == -1)
        return "";
    return this->values[i];
}

string DataRecord::getText(const string& key) const
{
    string value = this->getValue(key);
    // 若還沒填內容，則顯示提示，讓組員知道要去哪個檔案的哪一筆填寫
    if(value == "" || value == PLACEHOLDER)
        return "【待填入：" + this->where(key) + "】";
    return value;
}

int DataRecord::getInt(const string& key) const noexcept(false)
{
    int i = this->findKey(key);
    if(i == -1)
        throw logic_error(this->where(key) + " 缺少這個欄位");

    string value = trim(this->values[i]);
    try
    {
        size_t used = 0;
        int number = stoi(value, &used);   // 不是數字時 stoi 會丟出 invalid_argument
        // 若數字後面還有其他字（例如 "5分"），則也當作格式錯誤
        if(used != value.length())
            throw invalid_argument("extra characters");
        return number;
    }
    catch(const invalid_argument& e)
    {
        throw invalid_argument(this->where(key) + " 應該填整數，目前是「" + value + "」");
    }
    catch(const out_of_range& e)
    {
        throw out_of_range(this->where(key) + " 的數字太大：「" + value + "」");
    }
}

string DataRecord::where(const string& key) const
{
    return this->fileName + " 第 " + to_string(this->index) + " 筆的「" + key + "」";
}

vector<DataRecord> loadRecords(const string& fileName) noexcept(false)
{
    ifstream inFile(DATA_FOLDER + fileName);
    // 若檔案打不開，則丟出例外，由 main() 統一顯示錯誤訊息
    if(!inFile)
        throw runtime_error("找不到資料檔 " + DATA_FOLDER + fileName
                            + "（請確認是在專案最外層資料夾執行程式）");

    vector<DataRecord> records;
    DataRecord current(fileName, 1);
    string line;
    int lineNumber = 0;

    while(getline(inFile, line))
    {
        lineNumber++;
        // 若是 Windows 記事本存檔，第一行開頭會多 3 個看不見的字元（BOM），則去掉
        if(lineNumber == 1 && line.length() >= 3 && line.substr(0, 3) == "\xEF\xBB\xBF")
            line = line.substr(3);
        line = trim(line);

        // 若是空行或「#」開頭的說明行，則跳過
        if(line == "" || line[0] == '#')
            continue;

        size_t pos = line.find('=');
        if(pos == string::npos)
            throw logic_error(fileName + " 第 " + to_string(lineNumber)
                              + " 行沒有「=」，看不懂這一行：" + line);

        string key = trim(line.substr(0, pos));
        string value = trim(line.substr(pos + 1));

        // 若遇到新的 id 而且目前這筆已經有內容，則先存起來，再開始下一筆
        if(key == "id" && !current.isEmpty())
        {
            records.push_back(current);
            current = DataRecord(fileName, static_cast<int>(records.size()) + 1);
        }
        current.add(key, value);
    }
    if(!current.isEmpty())
        records.push_back(current);

    inFile.close();
    return records;
}
