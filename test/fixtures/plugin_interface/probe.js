(function pluginInterfaceProbe() {
  const tag = value => Object.prototype.toString.call(value);
  const functionShape = value => {
    let constructable = true;
    try { Reflect.construct(function () {}, [], value); }
    catch { constructable = false; }
    return {name: value.name, length: value.length,
      source: Function.prototype.toString.call(value),
      ownPrototype: Object.hasOwn(value, 'prototype'), constructable,
      ownKeys: Reflect.ownKeys(value).map(String),
      parentIsFunctionPrototype: Object.getPrototypeOf(value) === Function.prototype};
  };
  const primitive = value => value === undefined ? '<undefined>' :
    value !== null && typeof value === 'object' ? {tag: tag(value)} :
    typeof value === 'symbol' ? String(value) : value;
  const descriptorShape = descriptor => {
    const result = {enumerable: descriptor.enumerable, configurable: descriptor.configurable};
    if ('value' in descriptor) {
      Object.assign(result, {kind: 'data', writable: descriptor.writable,
        value: typeof descriptor.value === 'function' ? functionShape(descriptor.value) : primitive(descriptor.value)});
    } else {
      Object.assign(result, {kind: 'accessor',
        get: descriptor.get ? functionShape(descriptor.get) : null,
        set: descriptor.set ? functionShape(descriptor.set) : null});
    }
    return result;
  };
  const ownSurface = value => Object.fromEntries(Reflect.ownKeys(value).map(key =>
    [String(key), descriptorShape(Object.getOwnPropertyDescriptor(value, key))]));
  const outcome = operation => {
    try { return {returned: primitive(operation())}; }
    catch (error) { return {name: error.name, message: error.message}; }
  };
  const interfaceShape = constructor => ({
    function: functionShape(constructor),
    constructorSurface: ownSurface(constructor),
    prototypeSurface: ownSurface(constructor.prototype),
    prototypeKeys: Reflect.ownKeys(constructor.prototype).map(String),
    prototypeParentIsObject: Object.getPrototypeOf(constructor.prototype) === Object.prototype,
    prototypeConstructorIdentity: constructor.prototype.constructor === constructor,
    call: outcome(() => constructor()),
    construct: outcome(() => Reflect.construct(constructor, []))
  });

  const pluginPrototype = Plugin.prototype;
  const properties = ['name', 'filename', 'description', 'length'];
  const methods = ['item', 'namedItem'];
  let sideEffects = 0;
  const poison = new Proxy({}, {
    get() { sideEffects++; throw Error('unexpected argument inspection'); },
    getPrototypeOf() { sideEffects++; throw Error('unexpected prototype inspection'); }
  });
  const invalidReceivers = {};
  for (const [label, receiver] of [['plain', {}], ['prototype', pluginPrototype],
      ['forged', Object.create(pluginPrototype)], ['null', null], ['undefined', undefined],
      ['proxy', new Proxy({}, {get() { sideEffects++; throw Error('receiver trap'); }})]]) {
    const values = {};
    for (const name of properties) {
      const getter = Object.getOwnPropertyDescriptor(pluginPrototype, name).get;
      values[name] = outcome(() => getter.call(receiver));
    }
    for (const name of methods) values[name] = outcome(() => pluginPrototype[name].call(receiver, poison));
    invalidReceivers[label] = values;
  }
  const constructorArguments = {
    call: outcome(() => Plugin(poison)),
    construct: outcome(() => new Plugin(poison)),
    subclass: outcome(() => { class DerivedPlugin extends Plugin {} return new DerivedPlugin(); }),
    sideEffects
  };
  const iterator = pluginPrototype[Symbol.iterator];
  const collect = receiver => {
    const result = iterator.call(receiver);
    return [result.next(), result.next(), result.next()];
  };
  const iteratorBehavior = {
    sameAsArrayValues: iterator === Array.prototype.values,
    function: functionShape(iterator),
    genericArray: collect(['first', 'second']),
    genericObject: collect({0: 'one', length: 1}),
    null: outcome(() => iterator.call(null)),
    undefined: outcome(() => iterator.call(undefined))
  };

  const plugins = navigator.plugins;
  const mimeTypes = navigator.mimeTypes;
  const pluginRows = Array.from(plugins, (plugin, index) => ({
    name: plugin.name, filename: plugin.filename, description: plugin.description,
    length: plugin.length, tag: tag(plugin), instanceOfPlugin: plugin instanceof Plugin,
    prototypeIdentity: Object.getPrototypeOf(plugin) === Plugin.prototype,
    ownSurface: ownSurface(plugin),
    mimeTypes: Array.from(plugin, mime => ({
      type: mime.type, suffixes: mime.suffixes, description: mime.description,
      tag: tag(mime), instanceOfMimeType: mime instanceof MimeType,
      prototypeIdentity: Object.getPrototypeOf(mime) === MimeType.prototype,
      enabledPluginName: mime.enabledPlugin.name,
      enabledPluginIsContainingPlugin: mime.enabledPlugin === plugin,
      sameAsNavigatorMime: mime === mimeTypes.namedItem(mime.type),
      sameAsNamedLookup: mime === plugin.namedItem(mime.type),
      sameAsNamedProperty: mime === plugin[mime.type]
    })),
    itemZeroIdentity: plugin.item(0) === plugin[0],
    indexedLookupIdentity: plugins[index] === plugin,
    itemLookupIdentity: plugins.item(index) === plugin,
    namedMethodIdentity: plugins.namedItem(plugin.name) === plugin,
    namedPropertyIdentity: plugins[plugin.name] === plugin,
    namedLookupIdentity: plugins.namedItem(plugin.name) === plugin && plugins[plugin.name] === plugin,
    outOfRange: outcome(() => plugin.item(999)),
    unknownName: outcome(() => plugin.namedItem('unknown/mime')),
    missingItemArgument: outcome(() => plugin.item()),
    missingNamedItemArgument: outcome(() => plugin.namedItem())
  }));
  const validConversions = {};
  if (plugins.length) {
    const plugin = plugins[0];
    for (const method of methods) {
      let conversions = 0;
      const sentinel = new Error('conversion sentinel');
      const argument = {toString() { conversions++; throw sentinel; }, valueOf() { conversions++; throw sentinel; }};
      let sameSentinel = false;
      try { plugin[method](argument); } catch (error) { sameSentinel = error === sentinel; }
      validConversions[method] = {conversions, sameSentinel};
    }
  }
  const lookupIdentities = {};
  if (plugins.length && mimeTypes.length) {
    const plugin = plugins[0];
    const mime = plugin[0];
    Object.assign(lookupIdentities, {
      repeatedPluginIndex: plugins[0] === plugins[0],
      repeatedPluginItem: plugins.item(0) === plugins.item(0),
      repeatedPluginNamedItem: plugins.namedItem(plugin.name) === plugins.namedItem(plugin.name),
      pluginIndexVersusItem: plugins[0] === plugins.item(0),
      pluginIndexVersusNamedItem: plugins[0] === plugins.namedItem(plugin.name),
      pluginIndexVersusNamedProperty: plugins[0] === plugins[plugin.name],
      pluginNamedItemVersusNamedProperty: plugins.namedItem(plugin.name) === plugins[plugin.name],
      repeatedPluginMimeIndex: plugin[0] === plugin[0],
      repeatedPluginMimeItem: plugin.item(0) === plugin.item(0),
      repeatedPluginMimeNamedItem: plugin.namedItem(mime.type) === plugin.namedItem(mime.type),
      repeatedNavigatorMimeIndex: mimeTypes[0] === mimeTypes[0],
      repeatedNavigatorMimeItem: mimeTypes.item(0) === mimeTypes.item(0),
      repeatedNavigatorMimeNamedItem: mimeTypes.namedItem(mime.type) === mimeTypes.namedItem(mime.type),
      repeatedEnabledPlugin: mime.enabledPlugin === mime.enabledPlugin,
      pluginMimeEnabledPluginIsOwner: mime.enabledPlugin === plugin,
      navigatorMimeEnabledPluginName: mimeTypes[0].enabledPlugin.name
    });
  }

  return {
    interface: Object.assign({globalDescriptor: descriptorShape(Object.getOwnPropertyDescriptor(globalThis, 'Plugin'))}, interfaceShape(Plugin)),
    invalid_receivers: invalidReceivers,
    constructor_arguments: constructorArguments,
    invalid_receiver_side_effects: sideEffects,
    iterator: iteratorBehavior,
    planning: {
      pdfViewerEnabled: navigator.pdfViewerEnabled,
      pluginArray: interfaceShape(PluginArray),
      mimeTypeArray: interfaceShape(MimeTypeArray),
      mimeType: interfaceShape(MimeType),
      pluginsTag: tag(plugins), pluginLength: plugins.length,
      pluginsStable: plugins === navigator.plugins,
      pluginsPrototypeIdentity: Object.getPrototypeOf(plugins) === PluginArray.prototype,
      pluginsOwnSurface: ownSurface(plugins),
      pluginsFrozen: Object.isFrozen(plugins), pluginsIsArray: Array.isArray(plugins),
      mimeTypesTag: tag(mimeTypes), mimeTypesLength: mimeTypes.length,
      mimeTypesStable: mimeTypes === navigator.mimeTypes,
      mimeTypesPrototypeIdentity: Object.getPrototypeOf(mimeTypes) === MimeTypeArray.prototype,
      mimeTypesOwnSurface: ownSurface(mimeTypes),
      refresh: outcome(() => plugins.refresh()),
      refreshRetainsIdentity: plugins === navigator.plugins && (!plugins.length || plugins[0].name === pluginRows[0].name),
      rows: pluginRows, validConversions, lookupIdentities
    }
  };
})
