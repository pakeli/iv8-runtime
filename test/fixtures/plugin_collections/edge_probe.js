(function pluginCollectionEdges() {
  const summarize = value => value === undefined ? '<undefined>' :
    value !== null && typeof value === 'object' ? Object.prototype.toString.call(value) : value;
  const descriptor = (target, key) => {
    const value = Object.getOwnPropertyDescriptor(target, key);
    if (!value) return null;
    return {value: summarize(value.value), writable: value.writable,
      enumerable: value.enumerable, configurable: value.configurable};
  };
  const attempt = operation => {
    try { return {returned: summarize(operation())}; }
    catch (error) { return {name: error.name, message: error.message}; }
  };
  const targets = [['PluginArray', navigator.plugins, 'PDF Viewer'],
    ['MimeTypeArray', navigator.mimeTypes, 'application/pdf']];
  if (navigator.plugins.length) targets.push(['Plugin', navigator.plugins[0], 'application/pdf']);
  const inherited = {}, receiver = {}, proxyPrototype = {};
  for (const [kind, target, name] of targets) {
    inherited[kind] = {};
    receiver[kind] = {};
    for (const key of ['0', '999', name, 'unknownName']) {
      const child = Object.create(target);
      inherited[kind][key] = {
        before: attempt(() => child[key]),
        set: attempt(() => Reflect.set(child, key, 'child value')),
        after: attempt(() => child[key]),
        ownDescriptor: descriptor(child, key),
        targetValue: summarize(target[key])
      };
      const destination = {};
      receiver[kind][key] = {
        set: attempt(() => Reflect.set(target, key, 'receiver value', destination)),
        ownDescriptor: descriptor(destination, key),
        targetValue: summarize(target[key])
      };
    }
    const original = Object.getPrototypeOf(target);
    const cases = {};
    for (const mode of ['absent', 'present', 'throwHas', 'throwGet']) {
      const effects = [];
      const sentinel = new RangeError('prototype trap sentinel');
      const proxy = new Proxy(original, {
        has(object, key) {
          effects.push('has:' + String(key));
          if (key === name && mode === 'throwHas') throw sentinel;
          if (key === name && (mode === 'present' || mode === 'throwGet')) return true;
          return Reflect.has(object, key);
        },
        get(object, key, valueReceiver) {
          effects.push('get:' + String(key));
          if (key === name && mode === 'throwGet') throw sentinel;
          if (key === name && mode === 'present') return 'prototype value';
          return Reflect.get(object, key, valueReceiver);
        },
        getOwnPropertyDescriptor(object, key) {
          effects.push('descriptor:' + String(key));
          return Reflect.getOwnPropertyDescriptor(object, key);
        },
        getPrototypeOf(object) {
          effects.push('prototype');
          return Reflect.getPrototypeOf(object);
        }
      });
      Object.setPrototypeOf(target, proxy);
      const operations = {};
      for (const [label, action] of [
        ['get', () => target[name]], ['hasOwn', () => Object.hasOwn(target, name)],
        ['descriptor', () => descriptor(target, name)], ['in', () => name in target]
      ]) {
        effects.length = 0;
        try {
          const value = action();
          operations[label] = {returned: label === 'descriptor' ? value : summarize(value),
            effects: effects.slice()};
        } catch (error) {
          operations[label] = {sameSentinel: error === sentinel, name: error.name,
            message: error.message, effects: effects.slice()};
        }
      }
      Object.setPrototypeOf(target, original);
      cases[mode] = operations;
    }
    proxyPrototype[kind] = cases;
  }
  return {conditions: {pdfViewerEnabled: navigator.pdfViewerEnabled}, inherited, receiver,
    proxy_prototype: proxyPrototype};
})
