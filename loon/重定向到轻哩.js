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

  // A bounded HTML tokenizer for structural tags only. No DOM execution,
  // HTML reserialization or site JavaScript changes. Skip raw text, comments
  // and inert templates so strings containing <body> cannot mislead us.
  function readTag(html, at) {
    const m = html.slice(at, at + 100).match(/^<(\/?)([A-Za-z][A-Za-z0-9:-]*)(?=[\s/>])/);
    if (!m) return null;
    let quote = "";
    for (let i = at + m[0].length; i < html.length; i++) {
      const c = html[i];
      if (quote) { if (c === quote) quote = ""; continue; }
      if (c === "'" || c === '"') { quote = c; continue; }
      if (c === "<") return null;
      if (c === ">") return { name: m[2].toLowerCase(), closing: !!m[1], at, end: i + 1, attrs: html.slice(at + m[0].length, i) };
    }
    return null;
  }

  function attrsOf(text) {
    const attrs = Object.create(null);
    const re = /([^\s=/>]+)(?:\s*=\s*(?:"([^"]*)"|'([^']*)'|([^\s"'=<>]+)))?/g;
    let m;
    while ((m = re.exec(text))) {
      const key = m[1].toLowerCase();
      if (!(key in attrs)) attrs[key] = m[2] !== undefined ? m[2] : m[3] !== undefined ? m[3] : m[4] || "";
    }
    return attrs;
  }

  function decodePolicy(value) {
    return value.replace(/&(?:quot|apos|amp|#39|#34|#x27|#x22);/gi, m => {
      const k = m.toLowerCase();
      if (k === "&amp;") return "&";
      return (k === "&quot;" || k === "&#34;" || k === "&#x22;") ? '"' : "'";
    });
  }

  function locateBody(html) {
    const starts = [], closes = [], htmlCloses = [], policies = [];
    let document = false;
    let templateDepth = 0, foreignDepth = 0;
    const rawText = new Set(["script","style","title","textarea","xmp","iframe","noembed","noframes","noscript"]);
    let at = 0;
    while (at < html.length) {
      const pos = html.indexOf("<", at);
      if (pos < 0) break;
      if (html.startsWith("<!--", pos)) {
        const end = html.indexOf("-->", pos + 4);
        if (end < 0) return null;
        at = end + 3;
        continue;
      }
      if (/^<!doctype\s+html\b/i.test(html.slice(pos, pos + 32))) {
        const end = html.indexOf(">", pos + 2);
        if (end < 0 || starts.length || closes.length) return null;
        document = true; at = end + 1; continue;
      }
      if (html.startsWith("<![CDATA[",pos)) {
        const end=html.indexOf("]]>",pos+9);
        if (end<0 || !foreignDepth) return null;
        at=end+3;continue;
      }
      const tag = readTag(html, pos);
      if (!tag) {
        if (/^<\/?[A-Za-z]/.test(html.slice(pos,pos+5))) return null;
        at = pos + 1; continue;
      }
      at = tag.end;
      if (!tag.closing && tag.name === "plaintext") return null;
      if (!tag.closing && rawText.has(tag.name)) {
        const closing = new RegExp("</" + tag.name + "\\s*>", "ig");
        closing.lastIndex = at;
        const end = closing.exec(html);
        if (!end) return null;
        at = closing.lastIndex; continue;
      }
      if (tag.name === "template") {
        if (tag.closing) { if (!templateDepth) return null; templateDepth--; }
        else templateDepth++;
        continue;
      }
      if (templateDepth) continue;
      if (tag.name === "svg" || tag.name === "math") {
        if (tag.closing) { if (!foreignDepth) return null; foreignDepth--; }
        else if (!/\/\s*$/.test(tag.attrs)) foreignDepth++;
        continue;
      }
      if (foreignDepth) continue;
      if (tag.name === "html") {
        if (tag.closing) htmlCloses.push(tag.at);
        else document = true;
      } else if (tag.name === "body") {
        if (tag.closing) closes.push(tag.at);
        else starts.push(tag.end);
      } else if (tag.name === "meta" && !tag.closing) {
        const attrs=attrsOf(tag.attrs);
        if ((attrs["http-equiv"] || "").toLowerCase().trim() === "content-security-policy" && attrs.content) {
          policies.push(decodePolicy(attrs.content));
        }
      }
    }
    if (!document || templateDepth || foreignDepth || starts.length > 1 || closes.length > 1 || htmlCloses.length > 1) return null;
    if (starts.length === 1) {
      const start=starts[0];
      if ((closes.length && closes[0] < start) || (htmlCloses.length && htmlCloses[0] < start)) return null;
      if (!closes.length && !htmlCloses.length) return null;
      return { at: start, policies };
    }
    // HTML permits an omitted opening <body>. Only use an explicit closing
    // body in a proven document, not a fragment or an inferred arbitrary tag.
    if (closes.length === 1 && (!htmlCloses.length || htmlCloses[0] > closes[0])) return { at: closes[0], policies };
    return null;
  }

  function policyOptions(policies) {
    let style = true, frameAllowed = true;
    for (const raw of policies) {
      if (typeof raw !== "string" || !raw.trim()) continue;
      // An explicit sandbox/navigation restriction is not bypassed. Other
      // script/img/connect directives do not prohibit a plain anchor.
      if (/(?:^|[;,])\s*(?:sandbox|navigate-to)\b/i.test(raw)) return { blocked: true, style: false, frameAllowed: false };
      // Multiple HTTP policy values may be comma separated. Conservatively
      // avoid styling if ambiguous; retain the plain clickable link.
      if (raw.includes(",")) { style = false; frameAllowed = false; continue; }
      const directives = Object.create(null);
      for (const d of raw.split(";")) {
        const parts = d.trim().split(/\s+/);
        if (parts[0] && !(parts[0].toLowerCase() in directives)) directives[parts[0].toLowerCase()] = parts.slice(1);
      }
      const rule=directives["style-src-attr"] || directives["style-src"] || directives["default-src"];
      if (rule && (!rule.includes("'unsafe-inline'") || rule.some(v=>/^'(?:nonce-|sha(?:256|384|512)-)/i.test(v)))) style=false;
      // A custom scheme is not covered by wildcard, HTTPS or 'self'. Only
      // unrestricted frames or explicit lilite: permission allow auto attempt.
      const frameRule=directives["frame-src"] || directives["child-src"] || directives["default-src"];
      if (frameRule && (!frameRule.some(v=>v.toLowerCase()==="lilite:") || frameRule.includes("'none'"))) frameAllowed=false;
    }
    return { blocked:false, style, frameAllowed };
  }

  function experimentalAutoEnabled(ua) {
    return typeof $argument !== "undefined" && !!$argument && $argument.webviewAuto === true
      && !/micromessenger/i.test(ua) && /(?:^|[\s;(])qq\//i.test(ua);
  }

  function injectLink(response, target, autoEnabled) {
    if (!response || response.status !== 200) return { reason:"STATUS" };
    if (typeof response.body !== "string") return { reason:"BODY_UNAVAILABLE" };
    const type = header(response.headers, "Content-Type");
    if (!/^text\/html\s*(?:;|$)/i.test(type)) return { reason:"CONTENT_TYPE" };
    const charset = type.match(/;\s*charset\s*=\s*["']?([^;"'\s]+)/i);
    if (charset && !/^utf-?8$/i.test(charset[1])) return { reason:"ENCODING" };
    if (/attachment/i.test(header(response.headers, "Content-Disposition"))) return { reason:"ATTACHMENT" };
    const body=response.body;
    if (!body || body.length>2*1024*1024) return { reason:"BODY_SIZE" };
    if (/data-lilite-compat\s*=|id\s*=\s*["']lilite-compat-entry["']/i.test(body)) return { reason:"DUPLICATE" };
    const location=locateBody(body);
    if (!location) return { reason:"HTML_SHAPE" };
    const options=policyOptions([header(response.headers,"Content-Security-Policy"),...location.policies]);
    if (options.blocked) return { reason:"CSP_NAVIGATION" };
    const containerStyle=options.style ? ' style="position:fixed;top:12px;right:10px;z-index:2147483000;display:flex;flex-direction:column;gap:4px;align-items:flex-end;max-width:42vw"' : "";
    const linkStyle=options.style ? ' style="background:#00a1d6;color:#fff;text-decoration:none;border-radius:18px;padding:7px 10px;font:14px -apple-system,BlinkMacSystemFont,sans-serif;line-height:1.3;box-shadow:0 1px 5px #0003"' : "";
    // Exactly one hidden child-frame attempt per eligible document. This is
    // opt-in and may be blocked by the WebView/OS. Never navigate the main page.
    // The target is constructed solely from a validated document path.
    const autoMarkup=autoEnabled && options.frameAllowed ?
      '<iframe data-lilite-auto="1" src="' + target + '" hidden width="0" height="0" aria-hidden="true" tabindex="-1" referrerpolicy="no-referrer" title="轻哩自动打开"></iframe>' : "";
    const markup='<div data-lilite-compat="1"' + containerStyle + '><a id="lilite-compat-entry"' + linkStyle + ' href="' +
      target + '" rel="noreferrer" referrerpolicy="no-referrer">在轻哩打开</a></div>' + autoMarkup;
    const reason=(options.style ? "INJECTED_FIXED" : "INJECTED_PLAIN") +
      (autoEnabled ? (options.frameAllowed ? "_AUTO" : "_AUTO_CSP") : "");
    return { reason, body:body.slice(0,location.at)+markup+body.slice(location.at) };
  }

  function diagnostic(code) {
    // Fixed local codes only. Never log URI, UA, HTML, account info or headers.
    try { console.log("[LiLite-v5] " + code); } catch (_) {}
  }

  try {
    const isResponse=typeof $response !== "undefined";
    if (typeof $request === "undefined" || !documentRequest($request)) {
      if (isResponse) diagnostic("NOT_DOCUMENT");
      return PASS();
    }
    const target=targetFor($request.url);
    const ua=header($request.headers,"User-Agent");
    if (!target || !ua) { if(isResponse) diagnostic("NO_TARGET"); return PASS(); }
    const webview=embeddedWebView(ua);
    if (!isResponse) {
      if (webview) return PASS();
      return $done({response:{status:302,headers:{Location:target}}});
    }
    if (!webview || target==="lilite://home") { diagnostic("NOT_EMBEDDED_CONTENT"); return PASS(); }
    const outcome=injectLink($response,target,experimentalAutoEnabled(ua));
    diagnostic(outcome.reason);
    if (typeof outcome.body!=="string") return PASS();
    return $done({body:outcome.body});
  } catch (_) {
    diagnostic("SAFE_FAILURE");
    return PASS();
  }
})();
