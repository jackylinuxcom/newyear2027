# newyear2027：台北 101 跨年煙火 Linux（WR Linux 26 + unkernel 版）

在瀏覽器裡開機的小型 Linux，開機後顯示台北 101 煙火和新年祝福。按任意鍵進入 shell。

這個分支用 [Wind River Linux LTS 26](https://github.com/WindRiverLinux26) 的 OE-Core 與 BitBake
（Yocto 6.0 wrynose）建置，在 [unkernel](https://github.com/pithings/unkernel) 上執行：
Linux 核心、BusyBox 和煙火程式都直接編譯成 WebAssembly，不模擬 PC。
`main` 分支是 Buildroot + v86 版。

這是實驗，不是 Wind River 支援的組態：沒有使用 `wrlinux` 發行版層，核心是 unkernel 修補過的 7.4，不是 WR Linux 的 6.18。

## 瀏覽器需求

Chrome/Edge 137、Firefox 153、Safari 27 以上（需要 JSPI 與共享記憶體），並以 https 或 localhost 開啟。

## 修改祝福文字

編輯 `docs/greeting.txt` 即可，不需要重新編譯。UTF-8，最多 4 行，每行最多 78 欄（中文字佔 2 欄）。
網頁會把它打包成一段 cpio，接在 initramfs 後面。

## 本機測試

    python3 -m http.server 8000 -d docs

## 重新建置

    O=https://github.com/WindRiverLinux26 B=WRLINUX_10_26_LTS_RCPL0002
    git clone -b $B $O/bitbake
    git clone -b $B $O/oe-core
    git clone https://github.com/thomas-roos/meta-unkernel
    git -C meta-unkernel checkout a4ec556b65a943cf325e91ddee8c6960fad4460f
    git -C meta-unkernel apply /path/to/newyear2027/patches/meta-unkernel-wrlinux26.patch

在 `conf/bblayers.conf` 加入 `oe-core/meta`、`meta-unkernel` 和本目錄的 `meta-newyear`，在 `conf/local.conf` 設定：

    MACHINE = "unkernel-wasm32"
    DISTRO = "unkernel-tiny"

然後執行：

    bitbake newyear-image
    ./build-docs.sh <build>/tmp/deploy/images/unkernel-wasm32

第一次會編譯兩套 LLVM，需要較長時間。

## 元件與授權

| 元件 | 版本 | 授權 |
|---|---|---|
| Linux kernel + unkernel（`docs/unkernel/`） | 7.4 | GPL-2.0，SDK 為 MIT |
| BusyBox、musl（`docs/rootfs.cpio.gz`） | 1.37.0、1.2.6 | GPL-2.0、MIT |
| meta-unkernel（`patches/` 為移植修改） | `a4ec556b65a9` | MIT |
| coi-serviceworker | 0.1.7 | MIT |
| xterm.js | 6.0.0 | MIT |
