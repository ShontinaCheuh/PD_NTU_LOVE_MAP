# 台大心動座標：NTU Love Map

程式設計（115-1）期末專案｜汪汪隊立大功組

以台大校園為舞台的 C++ 文字戀愛冒險遊戲。目前是**最小可執行版本（MVP）**：
1 位男主角、3 個地點各 1 個事件、1 個最終地點、HE / BE 兩個結局。
所有劇情文字都還是「待填入」，執行時會顯示 `【待填入：檔案 第幾筆的「欄位」】`，
告訴大家要去哪裡填內容。

---

## 快速開始

在**專案最外層資料夾**（看得到 `src/` 和 `data/` 的那一層）打開終端機：

```bash
# 編譯：把 src 裡所有 .cpp 一起編譯成一個執行檔 NTULoveMap
g++ -std=c++17 src/*.cpp -o NTULoveMap

# 執行
./NTULoveMap
```

- Windows（PowerShell 或命令提示字元）：
  ```
  g++ -std=c++17 src/*.cpp -o NTULoveMap.exe
  chcp 65001
  NTULoveMap.exe
  ```
  `chcp 65001` 讓終端機用 UTF-8 顯示中文，不打的話中文可能變亂碼。
- 編譯器太舊、不支援 C++17 時，可以把 `-std=c++17` 改成 `-std=c++11`，程式兩種都能編譯。
- 一定要在專案最外層執行，程式才找得到 `data/`；否則會顯示「找不到資料檔」。

更詳細的步驟（第一次安裝編譯器、git commit / push）見
[docs/Git與本地測試教學.md](docs/Git與本地測試教學.md)。

---

## 專案結構

```text
PD_NTU_LOVE_MAP/
├── README.md
├── src/                   C++ 程式（.h 宣告、.cpp 實作，放在同一個資料夾）
│   ├── main.cpp           程式進入點：建立 Game、執行、統一處理例外
│   ├── Game.h/.cpp        遊戲流程：讀資料、串起 6 個畫面
│   ├── Character.h/.cpp   所有角色的抽象父類別
│   ├── Player.h/.cpp      玩家（繼承 Character）
│   ├── MaleLead.h/.cpp    男主角（繼承 Character）
│   ├── Event.h/.cpp       事件（抽象父類別 Event、子類別 ChoiceEvent）
│   ├── Location.h/.cpp    地點
│   ├── Item.h/.cpp        道具
│   ├── DataLoader.h/.cpp  讀取 data/ 文字檔
│   ├── ConsoleUI.h/.cpp   畫面輸出與鍵盤輸入的共用函式
│   └── Config.h           遊戲規則常數（想調數值改這裡）
├── data/                  劇情文字（不用寫程式，直接打字）
│   ├── intro.txt          標題、遊戲介紹、規則
│   ├── characters.txt     男主角
│   ├── locations.txt      地點
│   ├── events.txt         事件、對話、選項、分數
│   ├── items.txt          道具
│   └── endings.txt        HE / BE 結局與門檻
└── docs/
    ├── 分工與填寫說明.md     每個人負責什麼、怎麼填、怎麼擴充
    ├── 程式架構說明.md       類別關係、流程、C++ 技能用在哪裡
    └── Git與本地測試教學.md  編譯、執行、commit、push 的步驟
```

---

## 遊戲流程（對應組內《程設期末專案初步架構》）

| 初步架構 | 程式位置 | 畫面內容 |
|---|---|---|
| 1. 介紹文字 | `Game::showIntro()` | 標題、遊戲介紹、規則 → 輸入名字 → 「xxx 你好！」 |
| 2. 介紹角色 | `Game::chooseLead()` | 男主角敘述 → 輸入你要的男主 → 「你將和 xxx …」 |
| 3. 主界面 | `Game::showMainMenu()` | 地圖、事件清單（已通關/可/未開放）、好感度、熟悉度、道具 → 輸入地點代號 |
| 4. 地點 → 事件 → 主界面 | `Game::playEvent()`、`Event::play()` | 介紹、對話、選項 → 分數換算好感度 → 道具 → 回主界面 |
| 5. 所有東西都完成 | `Game::showFinalMenu()` | 地圖只剩最終地點（NEW） |
| 6. 結局介面 | `Game::showEnding()` | 依好感度進入 HE 或 BE |

---

## 使用到的 C++ 技能（課程要求至少 3 種）

| 技能 | 用在哪裡 |
|---|---|
| Inheritance | `Player`、`MaleLead` 繼承 `Character`；`ChoiceEvent` 繼承 `Event` |
| Polymorphism | `Character::showProfile()`、`Event::play()` 是純虛擬函式；`Game` 用父類別指標呼叫，執行各自的版本 |
| File I/O | `DataLoader` 用 `ifstream` 讀取 `data/*.txt`，劇情文字和程式邏輯分開 |
| Exception Handling | 資料檔不存在、格式錯誤、資料互相對不上時 `throw`，`main()` 統一 `catch` 顯示原因；輸入不是數字時 `readNumber()` 接住例外並重問 |

Operator Overloading、Template 的建議放置位置見 [docs/程式架構說明.md](docs/程式架構說明.md)。

---

## 分工（依初步架構）

| 組員 | 負責 |
|---|---|
| 闕 | 整體架構、`main.cpp`、`Game`（把所有東西串起來）、各類別宣告 |
| 沈 | `Event`（事件屬性 class）的細節與擴充 |
| 黃 | `data/intro.txt`、`data/characters.txt`（遊戲敘述、角色敘述、規則） |
| 魏 | `data/locations.txt`、`data/events.txt`、`data/items.txt`、`data/endings.txt`（事件、地點、道具、結局） |

詳細說明見 [docs/分工與填寫說明.md](docs/分工與填寫說明.md)。
