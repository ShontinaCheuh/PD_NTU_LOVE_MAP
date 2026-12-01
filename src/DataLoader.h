#ifndef DATALOADER_H
#define DATALOADER_H

#include <string>
#include <vector>

// =====================================================================
// 資料檔讀取工具（File I/O）
//
// data/ 裡的文字檔格式：
//   - 一行一個欄位，寫成「欄位名=內容」
//   - 「#」開頭的行是說明，空行會被略過
//   - 遇到「id=」就代表開始新的一筆資料
//   - 同一個欄位寫很多行，顯示時會自動換行
//
// 一筆資料讀進來後存成一個 DataRecord，
// 各個類別（Location、Event…）再從 DataRecord 拿自己需要的欄位。
// =====================================================================

class DataRecord
{
private:
    std::string fileName;            // 來自哪個檔案，出錯時用來提示
    int index;                       // 這是檔案中的第幾筆
    std::vector<std::string> keys;   // 欄位名稱
    std::vector<std::string> values; // 欄位內容，和 keys 一一對應

    // 找欄位在 keys 中的位置，找不到回傳 -1
    int findKey(const std::string& key) const;

public:
    DataRecord(const std::string& file, int idx);

    // 加入一個欄位；若同名欄位已存在，則把內容接在下一行
    void add(const std::string& key, const std::string& value);

    // 這筆資料是否還沒有任何欄位
    bool isEmpty() const;

    // 是否有這個欄位
    bool hasKey(const std::string& key) const;

    // 回傳欄位的原始內容，沒有這個欄位就回傳空字串
    std::string getValue(const std::string& key) const;

    // 回傳要顯示的文字；若欄位不存在、空白或是「待填入」，則回傳【待填入：…】提示
    std::string getText(const std::string& key) const;

    // 回傳整數欄位；欄位不存在或不是整數時丟出例外
    int getInt(const std::string& key) const noexcept(false);

    // 回傳「events.txt 第 2 筆的「title」」這種位置說明，給錯誤訊息和提示使用
    std::string where(const std::string& key) const;
};

// 讀取 data/ 中的一個檔案，回傳裡面所有的資料；檔案打不開或格式錯誤時丟出例外
std::vector<DataRecord> loadRecords(const std::string& fileName) noexcept(false);

// 去掉字串頭尾的空白、Tab 和 Windows 換行留下的 '\r'
std::string trim(const std::string& text);

#endif
