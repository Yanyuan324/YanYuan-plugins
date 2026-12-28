(function () {
  function inspect(req, res, opt) {
    if (!opt || opt.homeInspect !== true || Number(res.status) !== 200 ||
        typeof res.body !== "string" || res.body.length > 1048576) return;
    const m = /^https:\/\/api\.mcd\.cn\/bff\/portal\/home\/(index|app\/exclusive)(?:\?[^#\s]*)?$/.exec(req.url);
    if (!m) return;
    const root = JSON.parse(res.body);
    if (!root || typeof root !== "object" || root.success === false) return;
    const groups = ("data list items content contents children config layout sections sectionList " +
      "modules moduleList components componentList floors floorList blocks blockList " +
      "cards cardList banners bannerList activities activityList promotions promotionList " +
      "marketingList entries entryList icons iconList buttons buttonList actionList " +
      "services serviceList shortcuts shortcutList navigationList resources resourceList " +
      "homeData homeList exclusiveList module component section card banner button action activity service block").split(" ");
    const labels = ("name title subTitle subtitle mainTitle displayName text label " +
      "buttonTitle buttonText btnText cardTitle moduleName componentName activityName").split(" ");
    const visuals = "image imageUrl picUrl icon iconUrl bannerImage backgroundImage".split(" ");
    const kinds = new Map([
      ["2026年末狂欢","yearEnd"], ["年末狂欢","yearEnd"], ["去领取","claim"],
      ["领券","coupon"], ["去领券","coupon"], ["领券马上省","coupon"],
      ["更多优惠","moreDeals"], ["派对预定","party"], ["派对预订","party"],
      ["企业团餐","groupMeal"]
    ]);
    const own = (o,k) => Object.prototype.hasOwnProperty.call(o,k);
    const arrays = new Set(), images = new Set(), hits = new Map();
    let budget = 800, limited = false;
    function walk(obj, path, depth) {
      if (!obj || typeof obj !== "object") return;
      if (depth > 8 || --budget < 0) { limited = true; return; }
      if (Array.isArray(obj)) {
        const p = path + "[]";
        if (arrays.size < 10) arrays.add(p);
        else if (!arrays.has(p)) limited = true;
        if (obj.length > 64) limited = true;
        for (let i = 0; i < Math.min(64, obj.length); i++) {
          if (budget <= 0) { limited = true; break; }
          walk(obj[i], p, depth + 1);
        }
        return;
      }
      for (const key of visuals) {
        if (!own(obj,key)) continue;
        const field = path + "." + key;
        if (images.size < 6) images.add(field);
        else if (!images.has(field)) limited = true;
      }
      for (const key of labels) {
        if (!own(obj,key)) continue;
        const val = obj[key];
        if (typeof val !== "string" || val.length > 48) continue;
        const kind = kinds.get(val.replace(/\s+/g,""));
        if (!kind) continue;
        const id = kind + "@" + path + "." + key;
        if (hits.has(id) || hits.size < 12) hits.set(id, (hits.get(id) || 0) + 1);
        else limited = true;
      }
      for (const key of groups) {
        if (own(obj,key)) walk(obj[key], path + "." + key, depth + 1);
      }
    }
    if (own(root,"data")) walk(root.data, "data", 0);
    console.log("[YYMCD_HOME_RO_V1] " + JSON.stringify({
      source: m[1] === "index" ? "index" : "exclusive",
      arrays: Array.from(arrays), images: Array.from(images), hits: Array.from(hits),
      yellow: "unverified", limited
    }));
  }
  try { inspect($request, $response, $argument); } catch (_) {}
  $done({});
}());
