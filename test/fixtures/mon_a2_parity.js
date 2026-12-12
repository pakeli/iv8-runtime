(() => {
  function resultOf(operation) {
    try { return operation(); } catch (error) { return error.name; }
  }

  const owns = Object.prototype.hasOwnProperty;
  const receivers = [null, undefined, "a", {}, window].map(receiver =>
    resultOf(() => owns.call(receiver, receiver === "a" ? "length" : "NaN")));
  const shape = [owns.name, owns.length, Function.prototype.toString.call(owns),
                 Object.hasOwn(owns, "prototype"), resultOf(() => new owns())];

  const pattern = navigator.getGamepads();
  const vibration = resultOf(() => {
    // A mutable snapshot lets us detect an unintended iterator lookup.
    Object.defineProperty(pattern, Symbol.iterator, {get() { throw new Error("iterator"); }});
    return navigator.vibrate(pattern);
  });
  const rect = new DOMRect().toJSON();
  Object.defineProperty(rect, "x", {get() { return this === rect; }});
  const receiver = structuredClone(rect).x;
  const copy = structuredClone(JSON.parse('{"__proto__":{"ok":true}}'));
  const ownKey = [Object.getPrototypeOf(copy) === Object.prototype,
                  Object.hasOwn(copy, "__proto__"), copy.__proto__.ok];

  const languages = navigator.languages;
  const state = {languages, get same() { return this === state; }};
  Object.defineProperty(state, "hidden", {value: () => 0});
  state.map = new Map([[languages, state]]);
  state.set = new Set([languages]);
  history.replaceState(state, "");
  const saved = history.state;
  const historyResult = [saved.same, Object.hasOwn(saved, "hidden"),
                         saved.map.get(saved.languages) === saved, saved.set.has(saved.languages),
                         resultOf(() => history.pushState({languages, it: [1].values()}, ""))];
  return {receivers, shape, vibration, receiver, ownKey, historyResult};
})()
