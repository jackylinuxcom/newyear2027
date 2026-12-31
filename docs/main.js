"use strict";

const COLS = 80, ROWS = 24;
const statusLine = document.getElementById("status");

function fontSize() {
  const byWidth = (innerWidth - 32) / COLS / 0.61;
  const byHeight = (innerHeight - 60) / ROWS / 1.25;
  return Math.max(5, Math.min(22, Math.floor(Math.min(byWidth, byHeight) * 2) / 2));
}

function fail(message) {
  statusLine.textContent = message;
  statusLine.className = "error";
}

const term = new Terminal({
  cols: COLS,
  rows: ROWS,
  fontSize: fontSize(),
  fontFamily: "Menlo, Consolas, 'DejaVu Sans Mono', 'Noto Sans Mono CJK TC', monospace",
  theme: { background: "#0b1020" },
});
term.open(document.getElementById("terminal"));
addEventListener("resize", () => { term.options.fontSize = fontSize(); });

async function boot() {
  // Edit greeting.txt to change the message; Linux reads it over 9p at boot.
  const response = await fetch("greeting.txt", { cache: "no-cache" });
  if (!response.ok) throw new Error("greeting.txt: HTTP " + response.status);
  const greeting = new Uint8Array(await response.arrayBuffer());

  const emulator = new V86({
    wasm_path: "v86/v86.wasm",
    bios: { url: "v86/seabios.bin" },
    vga_bios: { url: "v86/vgabios.bin" },
    bzimage: { url: "bzImage" },
    cmdline: "console=ttyS0 tsc=reliable mitigations=off random.trust_cpu=on",
    memory_size: 128 * 1024 * 1024,
    filesystem: {},
    disable_keyboard: true,
    disable_mouse: true,
    disable_speaker: true,
    autostart: false,
  });
  window.emulator = emulator;

  emulator.add_listener("download-progress", e => {
    if (e.total) statusLine.textContent =
      `下載 ${e.file_name.split("/").pop()} ${Math.floor(e.loaded / e.total * 100)}%`;
  });
  emulator.add_listener("download-error", e => fail("下載失敗：" + e.file_name));

  // Decode here: xterm.js loses characters such as "。" (E3 80 82) when their
  // bytes arrive in separate writes.
  const decoder = new TextDecoder();
  emulator.add_listener("serial0-output-byte", byte => {
    const text = decoder.decode(Uint8Array.of(byte), { stream: true });
    if (text) term.write(text);
  });
  const encoder = new TextEncoder();
  term.onData(data => emulator.serial_send_bytes(0, encoder.encode(data)));

  emulator.add_listener("emulator-ready", async () => {
    try {
      await emulator.create_file("greeting.txt", greeting);
      await emulator.run();
      statusLine.textContent = "真正的 Linux 正在你的瀏覽器裡執行，點一下畫面即可輸入";
      term.focus();
    } catch (e) {
      fail("啟動失敗：" + e.message);
    }
  });
}

boot().catch(e => fail("啟動失敗：" + e.message));
