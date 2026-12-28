// Ordinary browsers retain the original LiLite scheme redirect.
// QQ and WeChat WebViews keep the actual Bilibili document. An optional
// local clickable notification is the only addition; never navigate automatically.
(function () {
  const PASS = () => $done({});
  const header = (headers, name) => {
    if (!headers || typeof headers !== "object") return "";
    const key = Object.keys(headers).find(k => k.toLowerCase() === name.toLowerCase());
    return key && typeof headers[key] === "string" ? headers[key] : "";
  };

  function targetFor(rawUrl) {
    // Deliberately parse only the exact original hosts/document paths.
    // No query data is copied to the deep link.
    if (typeof rawUrl !== "string" || rawUrl.length > 8192) return "";
    const m = rawUrl.match(/^https?:\/\/((?:www\.|m\.|space\.|live\.)?bilibili\.com)(\/[^?#]*)?(?:\?[^#]*)?$/i);
    if (!m) return "";
    const host = m[1].toLowerCase();
    const path = m[2] || "/";
    const main = host === "bilibili.com" || host === "www.bilibili.com" || host === "m.bilibili.com";
    let part;
    if (main && (part = path.match(/^\/video\/(BV[0-9A-Za-z]{1,64})\/?$/))) {
      return "lilite://video/" + part[1];
    }
    if (main && (part = path.match(/^\/bangumi\/play\/(ep|ss)(\d{1,20})\/?$/))) {
      return "lilite://bangumi/" + part[1] + part[2];
    }
    if ((part = path.match(/^\/(\d{1,20})\/?$/))) {
      if (host === "space.bilibili.com") return "lilite://space/" + part[1];
      if (host === "live.bilibili.com") return "lilite://live/" + part[1];
    }
    if (path === "/") return "lilite://home";
    return "";
  }

  function documentRequest(req) {
    if (!req || typeof req !== "object" || typeof req.method !== "string" || req.method.toUpperCase() !== "GET") return false;
    const dest = header(req.headers, "Sec-Fetch-Dest").toLowerCase();
    const mode = header(req.headers, "Sec-Fetch-Mode").toLowerCase();
    const accept = header(req.headers, "Accept").toLowerCase();
    if (dest && dest !== "document") return false;
    if (mode && mode !== "navigate") return false;
    if (/xmlhttprequest/i.test(header(req.headers, "X-Requested-With"))) return false;
    if (accept && !accept.includes("text/html") && !accept.includes("application/xhtml+xml") && !accept.includes("*/*")) return false;
    return true;
  }

  function embeddedWebView(ua) {
    // MQQBrowser alone also identifies the standalone QQ browser. Only the
    // explicit messaging-app markers opt into the safer WebView path.
    return /micromessenger|(?:^|[\s;(])qq\//i.test(ua);
  }

  function notifyOnce(response, target) {
    // Response-header phase only. No HTML body read, no network calls, and
    // never copy request queries, cookies, account state or other headers.
    if (!response || response.status !== 200 || target === "lilite://home") return;
    if (!/^text\/html\s*(?:;|$)/i.test(header(response.headers, "Content-Type"))) return;
    if (/attachment/i.test(header(response.headers, "Content-Disposition"))) return;
    if (typeof $persistentStore === "undefined" || typeof $notification === "undefined") return;
    if (typeof $persistentStore.read !== "function" || typeof $persistentStore.write !== "function" ||
        typeof $notification.post !== "function") return;
    const key = "com.yanyuan.lilite.notify.v1";
    const now = Date.now();
    const ttl = 25000;
    let recent = [];
    const stored = $persistentStore.read(key);
    if (stored) {
      if (typeof stored !== "string" || stored.length > 2048) return;
      try {
        const decoded = JSON.parse(stored);
        if (!Array.isArray(decoded)) return;
        recent = decoded.slice(-8).filter(entry =>
          Array.isArray(entry) && entry.length === 2 &&
          typeof entry[0] === "string" &&
          /^lilite:\/\/(?:video\/BV[0-9A-Za-z]{1,64}|bangumi\/(?:ep|ss)\d{1,20}|(?:space|live)\/\d{1,20})$/.test(entry[0]) &&
          typeof entry[1] === "number" && Number.isFinite(entry[1]) &&
          entry[1] <= now && now - entry[1] < ttl);
      } catch (_) { return; }
    }
    if (recent.some(entry => entry[0] === target)) return;
    // Persist before posting, so repeated responses or a notification error
    // do not spam. If storage cannot be written, deliver page untouched
    // without a notification.
    recent.push([target, now]);
    if ($persistentStore.write(JSON.stringify(recent.slice(-8)), key) !== true) return;
    $notification.post("重定向到轻哩", "B站链接已就绪", "点击在轻哩打开；当前网页可继续播放。", { openUrl: target });
  }

  try {
    if (typeof $request === "undefined" || !documentRequest($request)) return PASS();
    const target = targetFor($request.url);
    const ua = header($request.headers, "User-Agent");
    if (!target || !ua) return PASS();
    const webview = embeddedWebView(ua);
    if (typeof $response === "undefined") {
      if (webview) return PASS();
      return $done({ response: { status: 302, headers: { Location: target } } });
    }
    if (!webview) return PASS();
    notifyOnce($response, target);
    return PASS();
  } catch (_) {
    return PASS();
  }
})();
