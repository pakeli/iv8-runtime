(() => {
  const outcome = op => {
    try { return op(); } catch (e) { return [e.name, e.message]; }
  };
  const signature = fn => [fn.name, fn.length, Function.prototype.toString.call(fn),
    Object.hasOwn(fn, "prototype"), Object.getPrototypeOf(fn) === Function.prototype,
    outcome(() => { try { Reflect.construct(Object, [], fn); return true; } catch { return false; } })];
  const collection = document.getElementsByTagName("div");
  const protocols = [collection, document.all, navigator.plugins, navigator.mimeTypes,
    performance.eventCounts].map(value => {
      const proto = Object.getPrototypeOf(value);
      const desc = Object.getOwnPropertyDescriptor(proto, Symbol.iterator);
      return [signature(value[Symbol.iterator]), desc.writable, desc.enumerable, desc.configurable,
              value[Symbol.iterator] === (value === performance.eventCounts ? value.entries : Array.prototype.values)];
    });
  const invalid = {};
  for (const [label, value] of [["HTMLCollection", collection], ["HTMLAllCollection", document.all]]) {
    const proto = Object.getPrototypeOf(value);
    const getter = Object.getOwnPropertyDescriptor(proto, "length").get;
    for (const [name, fn] of [["length", getter], ["item", proto.item], ["namedItem", proto.namedItem]]) {
      invalid[label + "." + name] = [signature(fn), outcome(() => fn.call({}))];
    }
  }
  const cross = [[collection, document.all], [document.all, collection]].map(([value, other]) => {
    const proto = Object.getPrototypeOf(value);
    return [Object.getOwnPropertyDescriptor(proto, "length").get, proto.item, proto.namedItem]
        .map(fn => outcome(() => { fn.apply(other, [0]); return true; }));
  });
  const next = performance.eventCounts.entries().next;
  invalid.next = [signature(next), outcome(() => next.apply({}, []))];
  const task = console.createTask("trace");
  invalid.run = [signature(task.run), outcome(() => task.run.call({}, () => 1))];
  const writes = [[navigator, "userAgent"], [screen, "width"], [document, "nodeType"],
    [history, "length"], [localStorage, "length"], [collection, "length"],
    [navigator.plugins, "length"], [navigator.userAgentData.brands, "length"]].map(([obj, key]) => {
      const before = obj[key];
      obj[key] = 42;
      let threw = false;
      try { (function() { "use strict"; obj[key] = 43; })(); } catch(e) { threw = e instanceof TypeError; }
      return [obj[key] === before, threw, Reflect.set(obj, key, 44)];
    });
  return {protocols, invalid, cross, writes, missing: [navigator, document, window, localStorage, collection]
    .map(obj => [obj[Symbol.asyncIterator] === undefined, obj[Symbol("probe")] === undefined])};
})()
