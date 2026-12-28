/* McDonald's China splash-only response transformation.
 * Based on the endpoint and response shape documented by 杏九:
 * https://github.com/xingjiu29/McDonalds
 * Independently implemented. Fail open: never alter a nonmatching, failed,
 * non-JSON, or unexpected response.
 */
(function () {
  let result = {};
  try {
    const response = typeof $response === "object" && $response !== null ? $response : null;
    if (response && typeof response.body === "string") {
      const httpStatus = typeof response.status === "string" || typeof response.status === "number"
        ? Number(response.status) : NaN;
      if (!Number.isFinite(httpStatus) || (httpStatus >= 200 && httpStatus < 300)) {
        const value = JSON.parse(response.body);
        if (value !== null && typeof value === "object" && !Array.isArray(value) &&
            value.data !== null && typeof value.data === "object" &&
            Array.isArray(value.data.list) && value.data.list.length > 0) {
          const removed = value.data.list.length;
          value.data.list = [];
          result = {body: JSON.stringify(value)};
          if (typeof console !== "undefined" && typeof console.log === "function") {
            console.log("[McD splash] cleared items: " + removed);
          }
        }
      }
    }
  } catch (_) {
    result = {};
  }
  $done(result);
}());
