# 五萬點前夕｜HW4 雙人整合測試版

## Windows / PowerShell
使用 CMake 3.16 以上、支援 C++17 的 w64devkit（GCC、G++、mingw32-make）及支援 OpenGL 3.3 Core 的顯示卡驅動。請完整解壓，在含有 main.cpp 與 CMakeLists.txt 的目錄開啟終端機。vendor 已包含編譯所需的第三方原始碼。

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
.\build\hw4.exe
```

若找不到編譯器，請先將 w64devkit 的 bin 目錄加入目前終端機的 PATH。若換過編譯器，改用全新建置目錄。若 VSCode 執行時找不到 Shader，請把工作目錄設成專案根目錄。程式使用相對路徑，連結成功後會將 assets 和 shaders 複製到執行檔旁，更新素材後建議從根目錄執行。

## 操作與驗收
視窗預設 1280 × 720。R 從頭播放，空白鍵暫停或繼續，左右鍵暫停並跳動半秒，Esc 離開。30 秒停格，錄影時請先按 R。
- 0–7 秒檢查皇冠小人與紙花，7–14 秒跟隨 K 棒及五萬點標牌。
- 14 秒轉色且鏡頭定格半秒。15.2、16.6、18、20 秒各有一次撞擊與衰減震動。
- 23 秒起 K 棒切成線框，鏡頭拉遠。重播不應殘留爆炸狀態。

## 程式分工與整合
A 的 core/Shader.*、四組特效 Shader 與五張圖沿用原檔。B 的 main.cpp 管理視窗及時間，core/Camera.cpp 插值視角，core/SceneObjects.cpp 建立幾何、貼圖、角色、特效繪製，shaders/character.* 處理人物、地面與標牌。
K 棒依時間逐步增加傳入的點數。紙花及閃電也用 GL_POINTS。隕石使用 GL_TRIANGLES，依原始 meteor.geom 的叉積方向安排頂點順序。每顆隕石使用自己的撞擊時間及 meteorTexture。標牌讀取 50000.png。
若要合回共同 repo，在 feat/scene 分支加入 main.cpp、core/Camera.*、core/SceneObjects.*、shaders/character.*、assets/data、README.md 和新增的建置檔 CMakeLists.txt、vendor。先與組員確認共用建置檔。不要提交 build 目錄。

## 尚待完成
assets/data/taiex_2026.txt 是依企劃高低點設計的 40 筆示意資料，未核實行情。正式引用前請換成已核對的資料並註明來源。每筆是一個未正規化的指數數值，以空白或換行隔開，不含千分位、日期或表頭。最高點須落在序列中間，會自動對到 14 秒。高度映射基準為 28963 到 50000。K 棒只表達指數高度。
本版標牌直接消失，K 棒壓縮後切成線框，未做標牌碎裂與 K 棒獨立碎片。音效、字幕、YouTube、報告與正式打包另行處理。

## 第三方來源
- GLFW https://www.glfw.org/ （vendor/glfw/LICENSE.md，取自 imgui-bundle 1.93.101 原始碼包）
- GLM https://github.com/g-truc/glm （vendor/glm/copying.txt，取自 PyGLM 2.8.5 原始碼包）
- GLAD https://github.com/Dav1dde/glad （0.1.36 產生的 OpenGL 3.3 Core 載入器，vendor/glad/LICENSE）
- stb_image https://github.com/nothings/stb （v2.29，授權在標頭內，取自 imgui-bundle 1.93.101 原始碼包）
