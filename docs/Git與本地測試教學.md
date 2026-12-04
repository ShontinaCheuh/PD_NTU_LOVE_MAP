# Git 與本地測試教學

---

## 0. 第一次使用前（每台電腦只要做一次）

### Mac
打開「終端機」（Terminal，可用 Spotlight 搜尋），輸入：

```bash
xcode-select --install
```

跳出視窗就按「安裝」。裝完輸入 `g++ --version`，有出現版本號就代表可以編譯了。
（若顯示「already installed」，代表本來就裝好了。）

### Windows
裝 MinGW-w64（或課堂上用的 Dev-C++ 附的 g++），並把 g++ 加到 PATH。
另外安裝 [Git for Windows](https://git-scm.com/download/win)。

---

## 1. 本地測試：編譯並執行

```bash
# 1. 進到專案資料夾（路徑換成你自己的）
cd ~/PD_NTU_LOVE_MAP

# 2. 編譯：src 裡所有 .cpp 一起編譯，-o 後面是執行檔名稱
g++ -std=c++17 src/*.cpp -o NTULoveMap

# 3. 執行
./NTULoveMap
```

- 第 2 步沒有任何輸出，就代表編譯成功。有錯誤時會顯示檔名和行號。
- 改了 `src/` 裡的程式要重新編譯（第 2 步）；只改 `data/` 的文字不用重新編譯，直接重新執行。
- 每按一次 Enter 會清空畫面換下一頁；想提早離開遊戲按 `Ctrl + C`。
- Windows：執行檔名稱用 `NTULoveMap.exe`，在 PowerShell 要打 `.\NTULoveMap.exe`。程式會自動切換成 UTF-8；若中文仍是亂碼，先輸入 `chcp 65001` 再執行。建議在「Windows 終端機」（Windows Terminal）裡執行，不要直接雙擊執行檔，顏色和字型才會和 Mac 接近（詳見 README）。

### 測試清單（push 前至少跑一次）
- [ ] 編譯沒有錯誤
- [ ] 從輸入名字一路玩到結局，中途沒有當掉
- [ ] 輸入亂打的字（例如 `abc`、`99`）時，會請你重新輸入
- [ ] 自己負責的文字都出現在正確的位置

---

## 2. 看看目前的 Git 狀態

```bash
git status          # 哪些檔案改過、還沒 commit
git log --oneline   # 歷史紀錄，最上面是最新的 commit
git diff            # 改了哪些內容（按 q 離開）
```

---

## 3. 提交修改（commit）

```bash
git add .                         # 把所有修改加入這次提交
git commit -m "簡短說明改了什麼"     # 建立一個 commit（只存在你的電腦）
```

`.gitignore` 已經設定好，編譯出來的執行檔 `NTULoveMap` 不會被加進去。

---

## 4. 上傳到 GitHub（push）

```bash
git push origin main
```

第一次 push 時，GitHub 會要求登入。兩種方式擇一：

### 方法 A：用 VS Code（最簡單）
1. 用 VS Code 打開專案資料夾。
2. 左邊點「原始檔控制」（Source Control）圖示。
3. 點「同步變更」（Sync Changes）或「⋯ → Push」。
4. 跳出 GitHub 登入時，用瀏覽器登入並授權。之後就不用再登入。

### 方法 B：終端機＋Personal Access Token
1. GitHub 網頁右上角頭像 → Settings → Developer settings
   → Personal access tokens → Tokens (classic) → Generate new token。
2. 勾選 `repo`，產生後**複製這串 token**（只會顯示一次）。
3. 執行 `git push origin main`：
   - Username 輸入 GitHub 帳號
   - Password **貼上 token**（不是你的 GitHub 密碼，貼上時畫面不會顯示任何字是正常的）
4. Mac 會用鑰匙圈記住，下次就不用再輸入。

push 成功後，到 https://github.com/ShontinaCheuh/PD_NTU_LOVE_MAP 重新整理就看得到。

---

## 5. 組員加入

1. **repo 擁有者**：GitHub repo 頁面 → Settings → Collaborators → Add people，輸入組員的 GitHub 帳號。
2. **組員**：接受邀請後下載專案：
   ```bash
   git clone https://github.com/ShontinaCheuh/PD_NTU_LOVE_MAP.git
   cd PD_NTU_LOVE_MAP
   ```
3. 每次開始工作前，先拿最新版本：
   ```bash
   git pull
   ```

---

## 6. 用分支各自開發（建議）

```bash
git switch main
git pull                              # 先更新到最新
git switch -c shen-keyword-event      # 開一個新分支（名字自己取）

# ……改程式、編譯、測試……

git add .
git commit -m "新增 KeywordEvent"
git push -u origin shen-keyword-event # 上傳自己的分支
```

然後到 GitHub 頁面按「Compare & pull request」開 Pull Request。
確認可以執行後，再按「Merge」合併到 main。

### 遇到衝突（conflict）
兩個人改了同一個檔案的同一段時，`git pull` 會顯示 CONFLICT。
VS Code 會用顏色標出兩個版本，選要保留哪一個（或兩個都留）、存檔，然後：

```bash
git add .
git commit -m "解決衝突"
```
