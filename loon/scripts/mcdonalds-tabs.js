// Reference: https://github.com/JY-Mar/PxyScr/blob/main/scripts/McDonald/remove_tabs.js
(function () {
  const stats = {tabBars: false, gold: 0, mall: 0, lottery: 0, removed: 0, reason: "error"};
  let out = {};
  function run() {
    if (!/^https:\/\/api\.mcd\.cn\/bff\/portal\/home\/tabBar(?:\?[^#\s]*)?$/.test($request.url)) return "url";
    if (typeof $response.body !== "string" || !$response.body) return "no_body";
    let json;
    try { json = JSON.parse($response.body); } catch (_) { return "invalid_json"; }
    const tabs = json && json.data && json.data.tabBars;
    if (!Array.isArray(tabs)) return "no_tabBars";
    stats.tabBars = true;
    if (json.success === false) return "failed_response";
    if (tabs.some(t => !t || typeof t !== "object" || Array.isArray(t))) return "invalid_item";
    const lottery = typeof $argument === "object" && $argument && $argument.lottery === true;
    const keep = tabs.filter(t => {
      const g = t.name === "麦金卡" || t.nameEn === "My Gold";
      const m = t.name === "麦麦商城" || t.nameEn === "M-Mall";
      const l = t.name === "积分抽奖";
      if (g) stats.gold++;
      if (m) stats.mall++;
      if (l) stats.lottery++;
      return !(g || m || (lottery && l));
    });
    if (keep.length === tabs.length) return stats.lottery ? "lottery_off" : "no_match";
    if (keep.length < 2) return "min_two";
    json.data.tabBars = keep;
    out = {body: JSON.stringify(json)};
    stats.removed = tabs.length - keep.length;
    return "rewritten";
  }
  try { stats.reason = run(); } catch (_) { out = {}; }
  try { console.log("[YYMCD_TABS_V2] " + JSON.stringify(stats)); } catch (_) {}
  $done(out);
}());
