(function pluginCollectionsProbe() {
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


  const plugins = navigator.plugins;
  const mimes = navigator.mimeTypes;
  const summarize = value => {
    if (value === undefined) return '<undefined>';
    if (value === null || typeof value !== 'object') return value;
    const kind=tag(value);
    if (kind==='[object Plugin]') return {tag:kind,name:value.name,filename:value.filename,description:value.description,length:value.length};
    if (kind==='[object MimeType]') return {tag:kind,type:value.type,suffixes:value.suffixes,description:value.description,enabledPluginName:value.enabledPlugin.name};
    return {tag:kind};
  };
  const attempt=operation=>{try{return {returned:summarize(operation())};}catch(error){return {name:error.name,message:error.message};}};
  const targets={PluginArray:plugins,MimeTypeArray:mimes};
  if(plugins.length){targets.Plugin=plugins[0];targets.MimeType=mimes[0];}
  const interfaces=Object.fromEntries([Plugin,PluginArray,MimeTypeArray,MimeType].map(ctor=>[ctor.name,
    Object.assign({globalDescriptor:descriptorShape(Object.getOwnPropertyDescriptor(globalThis,ctor.name))},interfaceShape(ctor))]));
  const collections={};
  for(const [name,target] of Object.entries(targets)){
    collections[name]={tag:tag(target),prototypeIdentity:Object.getPrototypeOf(target)===globalThis[name].prototype,
      isArray:Array.isArray(target),extensible:Object.isExtensible(target),frozen:Object.isFrozen(target),
      ownKeys:Reflect.ownKeys(target).map(String),keys:Object.keys(target),ownSurface:ownSurface(target),
      entries:name==='MimeType'?null:Array.from(target,summarize)};
  }
  collections.PluginArray.sameObject=plugins===navigator.plugins;
  collections.MimeTypeArray.sameObject=mimes===navigator.mimeTypes;
  const lookups={},conversions={},invalidReceivers={};
  for(const [name,target] of Object.entries(targets)){
    const prototype=globalThis[name].prototype;
    invalidReceivers[name]={};
    const poison={toString(){throw Error('argument touched');},valueOf(){throw Error('argument touched');}};
    for(const key of Reflect.ownKeys(prototype)){
      if(typeof key!=='string'||key==='constructor')continue;
      const descriptor=Object.getOwnPropertyDescriptor(prototype,key);
      if(descriptor.get)invalidReceivers[name][key]=attempt(()=>descriptor.get.call({}));
      else if(typeof descriptor.value==='function')invalidReceivers[name][key]=attempt(()=>descriptor.value.call({},poison));
    }
    if(name==='MimeType')continue;
    const knownName=name==='PluginArray'?'PDF Viewer':'application/pdf';
    lookups[name]={index0:summarize(target[0]),index1:summarize(target[1]),index999:summarize(target[999]),
      knownName:summarize(target[knownName]),unknownName:summarize(target['not-installed']),
      hasZero:0 in target,has999:999 in target,hasName:knownName in target,hasUnknown:'not-installed' in target,
      itemMissing:attempt(()=>target.item()),namedMissing:attempt(()=>target.namedItem()),
      item999:attempt(()=>target.item(999)),namedUnknown:attempt(()=>target.namedItem('not-installed')),
      iteratorIdentity:prototype[Symbol.iterator]===Array.prototype.values};
    const itemCases=[['undefined',undefined],['null',null],['zero',0],['one',1],['negative',-1],['fraction',1.9],
      ['wrap',4294967296],['nan',NaN],['infinity',Infinity],['string','1'],['true',true],['bigint',1n],['symbol',Symbol('index')]];
    const namedCases=[['undefined',undefined],['null',null],['known',knownName],['upper',knownName.toUpperCase()],
      ['zero',0],['bigint',1n],['symbol',Symbol('name')]];
    conversions[name]={item:Object.fromEntries(itemCases.map(([key,value])=>[key,attempt(()=>target.item(value))])),
      namedItem:Object.fromEntries(namedCases.map(([key,value])=>[key,attempt(()=>target.namedItem(value))]))};
    for(const method of ['item','namedItem']){
      let coercions=0;const sentinel=Error('original conversion error');
      const value={toString(){coercions++;throw sentinel;},valueOf(){coercions++;throw sentinel;}};
      let sameSentinel=false;
      try{target[method](value)}catch(error){sameSentinel=error===sentinel;}
      conversions[name][method+'Throws']={coercions,sameSentinel};
    }
  }
  const identities={pluginsStable:plugins===navigator.plugins,mimesStable:mimes===navigator.mimeTypes};
  if(plugins.length){const plugin=plugins[0],mime=plugin[0];Object.assign(identities,{
    pluginsIndexStable:plugins[0]===plugins[0],pluginsItemStable:plugins.item(0)===plugins.item(0),
    pluginIndexItem:plugins[0]===plugins.item(0),pluginIndexNamed:plugins[0]===plugins.namedItem(plugin.name),
    pluginIndexNamedProperty:plugins[0]===plugins[plugin.name],pluginMimeIndexStable:plugin[0]===plugin[0],
    pluginMimeItemStable:plugin.item(0)===plugin.item(0),pluginMimeNamedStable:plugin.namedItem(mime.type)===plugin.namedItem(mime.type),
    pluginMimeIndexItem:plugin[0]===plugin.item(0),mimeEnabledStable:mime.enabledPlugin===mime.enabledPlugin,
    mimeEnabledOwner:mime.enabledPlugin===plugin,navMimeIndexStable:mimes[0]===mimes[0],
    navMimeIndexItem:mimes[0]===mimes.item(0),navMimeIndexNamed:mimes[0]===mimes.namedItem(mime.type),
    navMimeEnabledOwner:mimes[0].enabledPlugin===plugins[0],pluginMimeVersusNav:plugin[0]===mimes[0]});}
  const refresh={omitted:attempt(()=>plugins.refresh()),false:attempt(()=>plugins.refresh(false)),
    undefined:attempt(()=>plugins.refresh(undefined)),null:attempt(()=>plugins.refresh(null)),
    zero:attempt(()=>plugins.refresh(0)),empty:attempt(()=>plugins.refresh(''))};
  const prototypeShadow={};
  for(const [name,target] of Object.entries(targets)){
    if(name==='MimeType')continue;
    const key=name==='PluginArray'?'PDF Viewer':'application/pdf';
    const prototype=Object.getPrototypeOf(target),saved=Object.getOwnPropertyDescriptor(prototype,key);
    Object.defineProperty(prototype,key,{value:'prototype shadow',configurable:true});
    prototypeShadow[name]={value:summarize(target[key]),hasOwn:Object.hasOwn(target,key),
      descriptor:primitive(Object.getOwnPropertyDescriptor(target,key)),ownKeys:Reflect.ownKeys(target).map(String),
      objectKeys:Object.keys(target),namedItem:summarize(target.namedItem(key)),
      defineOwn:Reflect.defineProperty(target,key,{value:'own shadow',writable:true,configurable:true,enumerable:true}),
      ownValue:summarize(target[key]),ownProperty:Object.hasOwn(target,key)};
    Reflect.deleteProperty(target,key);
    if(saved)Object.defineProperty(prototype,key,saved);else delete prototype[key];
    prototypeShadow[name].restored=summarize(target[key]);
  }
  const mutations={};
  for(const [name,target] of Object.entries(targets)){
    const named=name==='PluginArray'?'PDF Viewer':name==='MimeType'?'type':'application/pdf';
    const row={};
    for(const key of ['0',named,'999','custom','length']){
      const describe=()=>{const d=Object.getOwnPropertyDescriptor(target,key);return d?descriptorShape(d):null;};
      row[key]={before:describe(),set:attempt(()=>Reflect.set(target,key,'changed')),afterSet:describe(),
        delete:attempt(()=>Reflect.deleteProperty(target,key)),afterDelete:describe(),
        define:attempt(()=>Reflect.defineProperty(target,key,{value:'defined',writable:true,enumerable:true,configurable:true})),
        afterDefine:describe()};
      // Delete custom/shadow own data while intrinsic legacy entries reject deletion.
      Reflect.deleteProperty(target,key);
    }
    row.reflectPrevent=attempt(()=>Reflect.preventExtensions(target));
    row.objectPrevent=attempt(()=>{Object.preventExtensions(target);return 'same';});
    row.seal=attempt(()=>{Object.seal(target);return 'same';});
    row.freeze=attempt(()=>{Object.freeze(target);return 'same';});
    row.extensible=Object.isExtensible(target);row.frozen=Object.isFrozen(target);
    mutations[name]=row;
  }
  return {conditions:{pdfViewerEnabled:navigator.pdfViewerEnabled},interfaces,collections,lookups,
    conversions,invalid_receivers:invalidReceivers,identities,prototype_shadow:prototypeShadow,refresh,mutations};
})
