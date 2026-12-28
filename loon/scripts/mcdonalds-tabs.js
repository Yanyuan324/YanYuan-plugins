// Interface reference: https://github.com/JY-Mar/PxyScr/blob/main/scripts/McDonald/remove_tabs.js
(function () {
  function filter(req, res, lottery) {
    if (!/^https:\/\/api\.mcd\.cn\/bff\/portal\/home\/tabBar(?:\?[^#\s]*)?$/.test(req.url) ||
        Number(res.status) !== 200 || typeof res.body !== "string" || res.body.length > 524288) return {};
    const obj = JSON.parse(res.body);
    const tabs = obj && obj.data && obj.data.tabBars;
    if (!Array.isArray(tabs) || tabs.length < 3 || obj.success === false ||
        (obj.code != null && !/^(?:0+|200)$/.test(String(obj.code)))) return {};
    const names = new Set();
    for (const t of tabs) {
      if (!t || typeof t.name !== "string" || !t.name.trim() || names.has(t.name) ||
          (t.nameEn != null && typeof t.nameEn !== "string")) return {};
      names.add(t.name);
    }
    if (!names.has("首页") || !names.has("我的")) return {};
    const keep = tabs.filter(t => {
      if (t.name === "麦金卡") return !!t.nameEn && t.nameEn !== "My Gold";
      if (t.name === "麦麦商城") return !!t.nameEn && t.nameEn !== "M-Mall";
      return !(lottery && t.name === "积分抽奖" && !/order|cart|pay|delivery|pickup|coffee|menu|checkout/i.test(t.nameEn || ""));
    });
    if (keep.length === tabs.length || keep.length < 2) return {};
    // Skip lossy number conversions and duplicate keys.
    const compact = res.body.replace(/"(?:[^"\\]|\\.)*"|\s+/g,
      s => s[0] === '"' ? JSON.stringify(JSON.parse(s)) : "");
    if (JSON.stringify(obj) !== compact) return {};
    obj.data.tabBars = keep;
    return {body: JSON.stringify(obj)};
  }
  let result = {};
  try {
    const experimental = typeof $argument === "object" && $argument && $argument.lottery === true;
    result = filter($request, $response, experimental);
  } catch (_) {}
  $done(result);
}());
