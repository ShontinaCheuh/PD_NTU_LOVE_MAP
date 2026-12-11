# 台大心動座標：NTU Love Map

程式設計（115-1）期末專案｜汪汪隊立大功組

以台大校園為舞台的 C++ 文字戀愛冒險遊戲。
3 位男主角（許承煦、林予珩、江溯），各有 3 個地點的事件、1 個最終地點、HE / BE 兩個結局；
結局前會進入「走向他／走向門」的走路畫面，由玩家親手做最後的選擇。

---

## 給組員：在自己電腦把遊戲跑起來

### 第一次（只要做一次）

**1. 安裝編譯器和 Git**

| | Mac | Windows |
|---|---|---|
| 編譯器 | 打開「終端機」輸入 `xcode-select --install`，跳出視窗按安裝 | 安裝 MinGW-w64（或課堂用的 Dev-C++ 附的 g++），並加入 PATH |
| Git | 上一步會一起裝好 | 安裝 [Git for Windows](https://git-scm.com/download/win) |

裝好後輸入 `g++ --version`，看到版本號就成功了。

**2. 下載專案**（要先接受 GitHub 的 Collaborator 邀請）

```bash
git clone https://github.com/ShontinaCheuh/PD_NTU_LOVE_MAP.git
cd PD_NTU_LOVE_MAP
```

### 每次要測試時

在**專案最外層資料夾**（看得到 `src/` 和 `data/` 的那一層）開終端機：

**Mac**
```bash
cd ~/PD_NTU_LOVE_MAP                       # 路徑換成你放專案的位置
g++ -std=c++17 src/*.cpp -o NTULoveMap     # 編譯（沒有任何輸出就是成功）
./NTULoveMap                               # 執行
```

**Windows**（PowerShell）
```powershell
cd 你放專案的路徑\PD_NTU_LOVE_MAP
g++ -std=c++17 src/*.cpp -o NTULoveMap.exe
.\NTULoveMap.exe
```

- 每按一次 Enter 會清空畫面、換下一頁。中途想離開就按 `Ctrl + C`。
- 遊戲中可以隨時拉大、縮小視窗，畫面會自動用新的寬度重畫；視窗夠寬（約 105 欄以上）時主界面會分成左右兩欄。
- **只改 `data/` 的文字不用重新編譯**，直接重新執行就好；改了 `src/` 的程式才要重新編譯。
- 建議在專案最外層執行。若在別的資料夾執行（例如在 Finder 雙擊 `NTULoveMap`），程式會自動切換到執行檔所在的資料夾找 `data/`；執行檔被搬離專案資料夾時才會顯示「找不到資料檔」。
- **Windows 請用「Windows 終端機」（Windows Terminal）執行**，不要直接雙擊 `NTULoveMap.exe`：
  1. Windows 11 已內建；Windows 10 到 Microsoft Store 搜尋「Windows Terminal」免費安裝。
  2. 打開 Windows 終端機，用 `cd` 進入專案資料夾，再輸入 `.\NTULoveMap.exe`。
  3. 這樣顏色最完整，中文會用「微軟正黑體」顯示，看起來和 Mac 的「蘋方」差不多；雙擊執行跳出的舊式視窗通常是「細明體」，字型會和 Mac 不一樣。
- 終端機的字型是終端機自己的設定，程式無法控制。想讓每台電腦完全一樣，可以都安裝同一套等寬中文字型（例如免費的「更紗黑體 Sarasa Mono TC」），再到 Mac 終端機（設定 → 描述檔 → 字體）和 Windows 終端機（設定 → 預設值 → 外觀 → 字型）選它。
- Windows 程式會自動切換成 UTF-8；如果中文仍然是亂碼，先輸入 `chcp 65001` 再執行。如果中文變成方塊，在視窗標題列按右鍵 →「內容」→「字型」，改成有中文的字型（例如「細明體」）。
- 畫面配色在 `src/ConsoleUI.cpp` 最上方：`THEME = 2` 粉霧（淺色，預設）、`THEME = 1` 星夜（深色）。
  如果某台電腦顏色怪怪的，把 `USE_TRUE_COLOR` 改成 `false`；出現 `←[38;2` 之類的怪字，把 `USE_COLOR` 改成 `false`。
- 編譯器太舊、不支援 C++17 時，把 `-std=c++17` 改成 `-std=c++11`。

### 改完之後上傳

```bash
git pull                          # 1. 先拿到大家最新的版本
                                  # 2. 修改、編譯、從頭玩到結局確認沒問題
git add .                         # 3. 把修改加入
git commit -m "說明改了什麼"        # 4. 存成一個版本（只在自己電腦）
git push                          # 5. 上傳到 GitHub
```

第一次 push 要登入 GitHub。最簡單的方法：用 VS Code 打開專案，
左邊「原始檔控制」→「同步變更」，跟著瀏覽器登入即可。
其他方法、分支與衝突處理見 [docs/Git與本地測試教學.md](docs/Git與本地測試教學.md)。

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
│   ├── CampusMap.h/.cpp   主界面的彩色像素校園地圖
│   ├── Sprite.h/.cpp      讀小人圖檔（PPM）並縮小
│   ├── WalkScene.h/.cpp   結局前「走向他／走向門」的畫面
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
│   ├── endings.txt        每位男主角的 HE / BE 結局、門檻與最終地點
│   └── sprites/           結局前走路畫面的小人圖（.png 原圖＋同名 .ppm，程式讀 .ppm）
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
| 3. 主界面 | `Game::showMainMenu()` | 左欄：所有男主共用的彩色校園地圖（NEW = 可前往、◎ = 已通關、★ = 最終地點、灰色 = 未開放，包含其他男主的地點）；右欄：事件清單、好感度、熟悉度、道具 → 用滑鼠點地點（或按數字鍵）。終端機不能顯示顏色、視窗太窄或用檔案餵輸入時，自動改成文字版地圖＋輸入編號 |
| 4. 地點 → 事件 → 主界面 | `Game::playEvent()`、`Event::play()` | 開場介紹 → 1～12 段對話（每段一頁，有選項的段落累加分數）→ 總分換算好感度 → 道具 → 回主界面 |
| 5. 所有東西都完成 | `Game::showCompletion()` | 中繼畫面（不是主界面）：全部通關、目前狀態，地圖上的最終地點亮起「★ … NEW」，點它（或按 1）前往 |
| 5→6 結算 | `Game::showFinalLocation()` | 進入最終地點，結算好感度 |
| 6. 結局介面 | `Game::showEnding()` | 先進入走路畫面（← → 移動，畫面依視窗大小縮放，結算畫面會建議開全螢幕）：走到門口點裂開的愛心 → BE；走到男主角身邊點愛心 → 好感度、熟悉度都達門檻 → HE，否則 → BE；結局可以接一個有選項的結局事件（`he_event`、`be_event`），選項只改變他的回應 |
| 結束後 | `main()` | 詢問再玩一次（沿用名字，直接從選男主開始）或離開 |

---

## 使用到的 C++ 技能（課程要求至少 3 種）

| 技能 | 用在哪裡 |
|---|---|
| Inheritance | `Player`、`MaleLead` 繼承 `Character`；`ChoiceEvent` 繼承 `Event` |
| Polymorphism | `Character::showProfile()`、`Event::play()` 是純虛擬函式；`Game` 用父類別指標呼叫，執行各自的版本 |
| File I/O | `DataLoader` 用 `ifstream` 讀取 `data/*.txt`，劇情文字和程式邏輯分開；`Sprite` 用 `ifstream` 讀取 `data/sprites/*.ppm` 小人圖檔 |
| Exception Handling | 資料檔不存在、格式錯誤、資料互相對不上時 `throw`，`main()` 統一 `catch` 顯示原因；輸入不是數字時 `readNumber()` 接住例外並重問；圖檔讀不到時 `Sprite` 丟出例外，走路畫面先恢復終端機設定再往外丟 |

課程要求至少 3 種，而且要用在「合適、合理、必要」的地方，所以 Operator Overloading、Template 目前沒有使用，不為了湊數硬加。
真的要延伸功能時可以怎麼做，見 [docs/程式架構說明.md](docs/程式架構說明.md) 第 5 節。

---

## 分工（依初步架構）

| 組員 | 負責 |
|---|---|
| 闕 | 整體架構、`main.cpp`、`Game`（把所有東西串起來）、各類別宣告 |
| 沈 | `Event`（事件屬性 class）的細節與擴充 |
| 黃 | `data/intro.txt`、`data/characters.txt`（遊戲敘述、角色敘述、規則） |
| 魏 | `data/locations.txt`、`data/events.txt`、`data/items.txt`、`data/endings.txt`（事件、地點、道具、結局） |

詳細說明見 [docs/分工與填寫說明.md](docs/分工與填寫說明.md)。
