(() => {
  const attempt = fn => { try { const value = fn(); return {ok: true, value: value === undefined ? null : value}; }
    catch (error) { return {ok: false, name: error.name, message: error.message}; } };
  const shape = fn => ({name: fn.name, length: fn.length, source: Function.prototype.toString.call(fn),
    prototype: Object.hasOwn(fn, 'prototype')});
  const descriptor = (object, key) => { const d = Object.getOwnPropertyDescriptor(object, key);
    return {enumerable: d.enumerable, configurable: d.configurable,
      ...(Object.hasOwn(d, 'value') ? {writable: d.writable} : {get: shape(d.get), set: typeof d.set})}; };
  const observer = new PerformanceObserver(() => {});
  const result = {
    constructor: shape(PerformanceObserver), listConstructor: shape(PerformanceObserverEntryList),
    prototypeKeys: Reflect.ownKeys(PerformanceObserver.prototype).map(String),
    listPrototypeKeys: Reflect.ownKeys(PerformanceObserverEntryList.prototype).map(String),
    tag: Object.prototype.toString.call(observer), ownKeys: Reflect.ownKeys(observer).map(String),
    supportedDescriptor: descriptor(PerformanceObserver, 'supportedEntryTypes'),
    supportedStable: PerformanceObserver.supportedEntryTypes === PerformanceObserver.supportedEntryTypes,
    supportedFrozen: Object.isFrozen(PerformanceObserver.supportedEntryTypes),
    supportedBadReceiver: attempt(() => Object.getOwnPropertyDescriptor(PerformanceObserver, 'supportedEntryTypes').get.call({})),
    methods: Object.fromEntries(['observe', 'disconnect', 'takeRecords'].map(key => [key, {
      ...shape(observer[key]), descriptor: descriptor(PerformanceObserver.prototype, key),
      illegal: attempt(() => observer[key].call({}))}])),
    listMethods: Object.fromEntries(['getEntries', 'getEntriesByName', 'getEntriesByType'].map(key => [key, {
      ...shape(PerformanceObserverEntryList.prototype[key]), descriptor: descriptor(PerformanceObserverEntryList.prototype, key),
      illegal: attempt(() => PerformanceObserverEntryList.prototype[key].call({}))}])),
    errors: {
      noNew: attempt(() => PerformanceObserver(() => {})),
      noCallback: attempt(() => new PerformanceObserver()),
      badCallback: attempt(() => new PerformanceObserver(null)),
      listCtor: attempt(() => new PerformanceObserverEntryList()),
      missing: attempt(() => observer.observe()),
      null: attempt(() => observer.observe(null)),
      empty: attempt(() => observer.observe({})),
      number: attempt(() => observer.observe(1)),
      both: attempt(() => observer.observe({type: 'mark', entryTypes: ['mark']})),
      bufferedMultiple: attempt(() => observer.observe({entryTypes: ['mark'], buffered: false})),
      durationMultiple: attempt(() => observer.observe({entryTypes: ['mark'], durationThreshold: 0})),
      stringTypes: attempt(() => observer.observe({entryTypes: 'mark'})),
      emptyTypes: attempt(() => new PerformanceObserver(() => {}).observe({entryTypes: []})),
      unknownType: attempt(() => new PerformanceObserver(() => {}).observe({type: 'absent'})),
      mixed: attempt(() => {const p = new PerformanceObserver(() => {}); p.observe({type: 'mark'}); return p.observe({entryTypes: ['mark']});}),
      mixedAfterDisconnect: attempt(() => {const p = new PerformanceObserver(() => {}); p.observe({type: 'mark'}); p.disconnect(); return p.observe({entryTypes: ['mark']});})
    },
    optionOrder: (() => {const reads = []; new PerformanceObserver(() => {}).observe(new Proxy({type:'mark'}, {get(target, key) {reads.push(String(key)); return target[key];}})); return reads;})()
  };
  delete result.supportedBadReceiver.value;
  observer.disconnect();
  return result;
})()
