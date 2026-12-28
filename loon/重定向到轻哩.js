// Ordinary browsers retain the original LiLite scheme redirect.
// QQ and WeChat WebViews keep the actual Bilibili document. A plain,
// user-activated anchor is the only addition; never navigate automatically.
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

  function injectLink(response, target) {
    if (!response || response.status !== 200 || typeof response.body !== "string") return "";
    const type = header(response.headers, "Content-Type");
    if (!/^text\/html\s*(?:;|$)/i.test(type)) return "";
    const charset = type.match(/;\s*charset\s*=\s*["']?([^;"'\s]+)/i);
    if (charset && !/^utf-?8$/i.test(charset[1])) return "";
    if (/attachment/i.test(header(response.headers, "Content-Disposition"))) return "";
    // Do not alter or strip security policy. If explicit policy prohibits the
    // navigation, just deliver the original page.
    const csp = header(response.headers, "Content-Security-Policy");
    if (/(?:^|;)\s*(?:sandbox|navigate-to)\b/i.test(csp)) return "";
    const body = response.body;
    if (!body || body.length > 2 * 1024 * 1024 || /data-lilite-compat\s*=|id\s*=\s*["']lilite-compat-entry["']/i.test(body)) return "";
    if (/<meta\b[^>]*http-equiv\s*=\s*["']?Content-Security-Policy/i.test(body)) return "";
    if (!/^\s*(?:<!doctype\s+html[^>]*>\s*)?<html\b/i.test(body)) return "";
    // Insert only when one explicit body exists and the closing tag is present.
    // Ambiguous or non-document HTML fails open.
    const starts = Array.from(body.matchAll(/<body\b[^<>]*>/gi));
    const closes = Array.from(body.matchAll(/<\/body\s*>/gi));
    if (starts.length !== 1 || closes.length !== 1 || starts[0].index >= closes[0].index) return "";
    const beforeBody = body.slice(0, starts[0].index);
    if (!/<\/head\s*>\s*$/i.test(beforeBody)) return "";
    // Only a constant, locally generated scheme path (alphanumeric IDs).
    // Plain anchor, no script, iframe, navigation timer, CSS or network calls.
    const markup = '<div id="lilite-compat-entry" data-lilite-compat="1" role="note"><p><a href="' +
      target + '" rel="noreferrer" referrerpolicy="no-referrer">在轻哩打开</a>（如无法唤起，可继续使用网页播放）</p></div>';
    const at = starts[0].index + starts[0][0].length;
    return body.slice(0, at) + markup + body.slice(at);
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
    const modified = injectLink($response, target);
    if (!modified) return PASS();
    // Body only: Loon keeps original headers/status, handles transport lengths.
    return $done({ body: modified });
  } catch (_) {
    return PASS();
  }
})();
