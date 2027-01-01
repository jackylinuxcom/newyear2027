// The kernel needs shared memory, which browsers only give to a page served with
// the headers below. GitHub Pages cannot send them, so this service worker adds them.
// COEP must be "require-corp": Safari does not know "credentialless", and its workers
// would then get no shared memory and the kernel would panic.
"use strict";

addEventListener("install", () => skipWaiting());
addEventListener("activate", event => event.waitUntil(clients.claim()));

async function isolated(request) {
  let response = await fetch(request);
  // Safari hands over the bare "304 Not Modified" when it revalidates a worker's
  // script; asking by URL gives the cached file itself.
  if (response.status === 304) response = await fetch(request.url, { cache: "no-cache" });
  if (response.status === 0) return response;   // a redirect, for the browser to follow
  const headers = new Headers(response.headers);
  headers.set("Cross-Origin-Opener-Policy", "same-origin");
  headers.set("Cross-Origin-Embedder-Policy", "require-corp");
  headers.set("Cross-Origin-Resource-Policy", "same-origin");
  return new Response(response.body, { status: response.status, statusText: response.statusText, headers });
}

addEventListener("fetch", event => {
  const { request } = event;
  if (request.method === "GET" && new URL(request.url).origin === location.origin)
    event.respondWith(isolated(request));
});
