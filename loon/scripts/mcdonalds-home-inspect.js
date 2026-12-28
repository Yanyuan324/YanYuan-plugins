(function () {
  function inspect(req, res, opt) {
    if (!opt || opt.homeInspect !== true || Number(res.status) !== 200) return;
    const m = /^https:\/\/api\.mcd\.cn\/bff\/portal\/home\/(index|app\/exclusive)(?:\?[^#\s]*)?$/.exec(req.url);
    if (!m) return;
    const s = {
      source: m[1] === "index" ? "index" : "exclusive", root: "unknown",
      arrays: 0, objects: 0, depth: 0, embedded: 0, arrayPaths: [], objectPaths: [],
      hits: {}, filtered: false, limited: false, pathsLimited: false, yellow: "unverified"
    };
    function emit(reason) {
      s.reason = reason;
      console.log("[YYMCD_HOME_RO_V2] " + JSON.stringify(s));
    }
    if (typeof res.body !== "string" || !res.body) return emit("no_text_body");
    if (res.body.length > 524288) return emit("body_limit");
    let root;
    try { root = JSON.parse(res.body); } catch (_) { return emit("invalid_json"); }
    s.root = root === null ? "null" : Array.isArray(root) ? "array" : typeof root;
    const safe = new Set(("data result payload body content contents list items children config layout " +
      "name nameEn title subTitle subtitle mainTitle displayName text label buttonTitle buttonText " +
      "btnText cardTitle moduleName componentName activityName image imageUrl picUrl iconUrl " +
      "backgroundImage bannerImage type style activities entries dataList homePageData").split(" "));
    const parts = ("home exclusive page section module component floor block card banner activity " +
      "promotion marketing entry icon button action service shortcut navigation resource item " +
      "widget slot panel slide popup campaign channel product offer ad").split(" ");
    for (const part of parts) {
      for (const suffix of ["","s","List","Info","Data","Config","VO","Dto","Items","Content"])
        safe.add(part + suffix);
    }
    const labels = new Map([
      ["2026年末狂欢","yearEnd"], ["年末狂欢","yearEnd"], ["去领取","claim"],
      ["领券","coupon"], ["去领券","coupon"], ["领券马上省","coupon"],
      ["更多优惠","moreDeals"], ["派对预定","party"], ["派对预订","party"],
      ["企业团餐","groupMeal"]
    ]);
    const deny = /account|acct|user|member|profile|customer|personal|identity|openid|unionid|uid(?!e)|phone|mobile|email|contact|recipient|address|addr|location|latitude|longitude|geocode|coordinate|gps|order|checkout|cart|basket|pay(?!load)|wallet|bank|billing|invoice|transaction|balance|credit|auth|login|credential|session|cookie|token|secret|password|passwd|signature|apikey|deviceid|accesskey|ticket|passcode|pinvalue|shipping|cardnumber|security|privatekey|headers|prototype|constructor|^proto$|账号|帐号|账户|会员|用户|客户|个人|身份|手机|电话|邮箱|联系|收货|收件|地址|定位|坐标|经纬|订单|交易|购物车|支付|付款|钱包|银行卡|发票|余额|认证|授权|登录|密码|密钥|令牌/;
    function sensitive(k) {
      return deny.test(k.normalize("NFKC").toLowerCase().replace(/[^a-z0-9\u4e00-\u9fff]/g, ""));
    }
    function add(a, p, cap) {
      if (a.includes(p)) return;
      if (a.length < cap) a.push(p);
      else s.pathsLimited = true;
    }
    let budget = 3000, strings = false, decodeBudget = 12;
    function visit(v, path, d) {
      if (d > 16 || --budget < 0) { s.limited = true; return; }
      const arr = Array.isArray(v);
      if (v && typeof v === "object" && !arr) {
        for (const f of ["type","kind","category","moduleType","componentType","businessType","sectionType","blockType"]) {
          if (typeof v[f] === "string" && sensitive(v[f])) { s.filtered = true; return; }
        }
      }
      s.depth = Math.max(s.depth, d);
      const p = d + ":" + (d > 5 ? "$..." : "$") + path.slice(-5).join("");
      if (typeof v === "string") {
        strings = true;
        if (v.length <= 64) {
          const kind = labels.get(v.replace(/\s+/g,""));
          if (kind) {
            const hit = s.hits[kind] || (s.hits[kind] = {count: 0, paths: []});
            hit.count++;
            add(hit.paths, p, 2);
          }
        }
        if (/^\s*[\[{]/.test(v)) {
          if (v.length > 65536 || decodeBudget-- <= 0) { s.limited = true; return; }
          let inner;
          try { inner = JSON.parse(v); } catch (_) { return; }
          s.embedded++;
          visit(inner, path.concat(".<json>"), d + 1);
        }
        return;
      }
      if (!v || typeof v !== "object") return;
      if (arr) {
        s.arrays++;
        add(s.arrayPaths, p, 6);
        if (v.length > 128) s.limited = true;
        for (let i = 0; i < Math.min(128, v.length); i++) {
          if (budget <= 0) { s.limited = true; break; }
          visit(v[i], path.concat("[]"), d + 1);
        }
      } else {
        s.objects++;
        add(s.objectPaths, p, 6);
        const keys = Object.keys(v);
        if (keys.length > 256) s.limited = true;
        for (const k of keys.slice(0,256)) {
          if (budget <= 0) { s.limited = true; break; }
          if (sensitive(k)) { s.filtered = true; continue; }
          visit(v[k], path.concat(safe.has(k) ? "." + k : ".<?>"), d + 1);
        }
      }
    }
    visit(root, [], 0);
    emit(Object.keys(s.hits).length ? "matched" : s.limited ? "scan_limit" :
      !strings ? (s.filtered ? "no_text_after_filter" : "no_scanned_text") : "no_exact_label");
  }
  try { inspect($request, $response, $argument); } catch (_) {}
  $done({});
}());
