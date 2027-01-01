# newyear2027：台北 101 跨年煙火 Linux

在瀏覽器裡開機的小型 Linux，開機後顯示台北 101 煙火和新年祝福。按任意鍵進入 shell。

Linux 由 [Buildroot](https://buildroot.org/) 建置，在 [v86](https://github.com/copy/v86) 模擬器中執行。
全部是靜態檔案，`docs/` 由 GitHub Pages 直接提供。

## 兩個版本

| 版本 | 網址 | 原始碼 |
|---|---|---|
| Buildroot + v86 | <https://jackylinuxcom.github.io/newyear2027/> | `main` 分支 |
| WR Linux 26 + unkernel（實驗） | <https://jackylinuxcom.github.io/newyear2027/unkernel/> | [`unkernel-wrlinux26`](https://github.com/jackylinuxcom/newyear2027/tree/unkernel-wrlinux26) 分支，建置結果複製到 `docs/unkernel/` |

unkernel 版開啟較快、下載較小，但需要 Chrome/Edge 137、Firefox 153 或 Safari 27 以上。

## 修改祝福文字

編輯 `docs/greeting.txt` 即可（兩個版本共用），不需要重新編譯。UTF-8，最多 4 行，每行最多 78 欄（中文字佔 2 欄）。

## 本機測試

    python3 -m http.server 8000 -d docs

然後開啟 <http://localhost:8000>。

## 重新建置 Linux

只有修改 `buildroot/` 內容時才需要。下載並解開 Buildroot 2026.11，在本目錄執行：

    make -C /path/to/buildroot-2026.11 BR2_EXTERNAL=$PWD/buildroot O=$PWD/output newyear_v86_defconfig
    make -C output
    cp output/images/bzImage docs/

## 元件與授權

| 元件 | 版本 | 授權 |
|---|---|---|
| Linux kernel（`docs/bzImage`） | 7.4 | GPL-2.0 |
| BusyBox、musl（包在 bzImage 的 initramfs 內） | Buildroot 2026.11 所附版本 | GPL-2.0、MIT |
| v86 | 0.5.553 | BSD-2-Clause |
| SeaBIOS、VGABIOS | 取自 v86 commit `d7a5364d4c76` | LGPL |
| xterm.js | 6.0.0 | MIT |

bzImage 的完整原始碼可用上面的步驟取得，在建置目錄執行 `make legal-info` 會彙整所有原始碼與授權文字。
