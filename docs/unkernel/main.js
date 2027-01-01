"use strict";

const COLS = 80, ROWS = 24;
const statusLine = document.getElementById("status");

function fontSize() {
  const byWidth = (innerWidth - 32) / COLS / 0.61;
  const byHeight = (innerHeight - 60) / ROWS / 1.25;
  return Math.max(5, Math.min(22, Math.floor(Math.min(byWidth, byHeight) * 2) / 2));
}

function fail(message) {
  const link = document.createElement("a");
  link.href = "https://jackylinuxcom.github.io/newyear2027/";
  link.textContent = "改開相容版";
  statusLine.replaceChildren(message + "　", link);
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

async function load(url) {
  const response = await fetch(url, { cache: "no-cache" });
  if (!response.ok) throw new Error(`${url}: HTTP ${response.status}`);
  return new Uint8Array(await response.arrayBuffer());
}

// One file as a cpio archive ("newc"). Linux unpacks archives that follow each
// other in the initramfs, so this adds greeting.txt without a new image.
function cpio(name, data) {
  const encoder = new TextEncoder(), parts = [];
  const pad = n => new Uint8Array((4 - n % 4) % 4);
  const entry = (name, mode, data) => {
    const path = encoder.encode(name + "\0");
    const fields = [0, mode, 0, 0, 1, 0, data.length, 0, 0, 0, 0, path.length, 0];
    const head = encoder.encode("070701" + fields.map(f => f.toString(16).padStart(8, "0")).join(""));
    parts.push(head, path, pad(head.length + path.length), data, pad(data.length));
  };
  entry(name, 0o100644, data);
  entry("TRAILER!!!", 0, new Uint8Array());
  return parts;
}

// Shared memory needs headers that GitHub Pages cannot send: sw.js adds them, from
// the next load on. False: the browser still gives none.
async function isolate() {
  const ours = worker => !!worker && new URL(worker.scriptURL).pathname.endsWith("/sw.js");
  const workers = navigator.serviceWorker;
  if (!workers) return crossOriginIsolated;
  const registration = await workers.register("sw.js");
  // An earlier version of this page left another worker, which fails in Safari.
  if (crossOriginIsolated && (!workers.controller || ours(workers.controller))) {
    sessionStorage.removeItem("reloaded");
    return true;
  }
  if (sessionStorage.getItem("reloaded")) return false;
  for (let i = 0; i < 100 && !(ours(registration.active) && registration.active.state === "activated"); i++)
    await new Promise(done => setTimeout(done, 50));
  sessionStorage.setItem("reloaded", "1");
  location.reload();
  return new Promise(() => {});   // the page is going away
}

async function boot() {
  if (!("Suspending" in WebAssembly))
    return fail("這個瀏覽器太舊，需要 Chrome/Edge 137、Firefox 153 或 Safari 27 以上");
  if (!await isolate())
    return fail("無法啟用共享記憶體：請用 https 或 localhost 開啟，且不要使用無痕視窗");

  // Edit ../greeting.txt (both versions use it) to change the message.
  const [rootfs, greeting] = await Promise.all([load("rootfs.cpio.gz"), load("../greeting.txt")]);
  const initrd = new Uint8Array(await new Blob(
    [rootfs, new Uint8Array((4 - rootfs.length % 4) % 4), ...cpio("greeting.txt", greeting)]).arrayBuffer());

  const vm = new Worker("unkernel/unkernel.mjs", { type: "module" });
  // xterm.js loses characters whose bytes arrive in separate writes, so decode here.
  const decoder = new TextDecoder();
  let started = false;
  vm.onmessage = ({ data }) => {
    if (typeof data === "string") return fail(data);   // why the machine stopped
    term.write(decoder.decode(data, { stream: true }));
    if (!started) {
      started = true;
      statusLine.textContent = "真正的 Linux 正在你的瀏覽器裡執行，點一下畫面即可輸入";
      term.focus();
    }
  };
  vm.onerror = e => fail("啟動失敗：" + (e.message || "worker"));
  vm.postMessage({
    initrd,
    cpus: 2,   // programs need two; more only cost a phone memory
    memoryMiB: 64,
    consoleSize: { cols: COLS, rows: ROWS },
  });
  term.onData(input => vm.postMessage({ input }));
}

boot().catch(e => fail("啟動失敗：" + e.message));
