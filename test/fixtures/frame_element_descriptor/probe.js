() => {
  function shape(fn){return typeof fn==='function'?{name:fn.name,length:fn.length,source:Function.prototype.toString.call(fn),
    ownPrototype:Object.prototype.hasOwnProperty.call(fn,'prototype'),sameRealm:fn instanceof Function}:null;}
  const before=Object.getOwnPropertyDescriptor(window,'frameElement');
  const result={initialValueIsNull:window.frameElement===null,
    descriptor:{kind:'get' in before?'accessor':'data',configurable:before.configurable,enumerable:before.enumerable,
      writable:before.writable,get:shape(before.get),set:shape(before.set)},
    topConfigurable:Object.getOwnPropertyDescriptor(window,'top').configurable};
  try{if(before.get)before.get.call({});result.illegalReceiver='no getter or no error';}catch(e){result.illegalReceiver=e.name;}
  try{(()=>{'use strict';window.frameElement=17;})();result.strictAssignment='no error';}catch(e){result.strictAssignment=e.name;}
  let reads=0;
  try{Object.defineProperty(window,'frameElement',{get(){reads++;return null;},configurable:false,enumerable:false});
    result.redefinition={ok:true,valueIsNull:window.frameElement===null,reads,descriptor:{configurable:Object.getOwnPropertyDescriptor(window,'frameElement').configurable,enumerable:Object.getOwnPropertyDescriptor(window,'frameElement').enumerable}};
  }catch(e){result.redefinition={ok:false,name:e.name,message:e.message};}
  return result;
}
