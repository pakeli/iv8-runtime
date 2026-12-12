(() => {
  const order = [];
  const sentinel = new RangeError("sentinel");
  let calls = 0;
  const safe = new Blob(["offline"]).text();
  const task = scheduler.postTask(() => {
    calls++;
    throw sentinel;
  });
  const invalid = scheduler.postTask(0);
  const promises = [safe, task, invalid];
  const shapes = promises.map(value => [
    value instanceof Promise,
    Object.getPrototypeOf(value) === Promise.prototype,
    !Object.hasOwn(value, "then")
  ]);
  const observed = {shapes};
  safe.then(value => { observed.text = value; });
  invalid.catch(error => { observed.invalid = error.name; });
  task.catch(error => {
    observed.task = [error === sentinel, error.name, error.message, calls];
  });
  order.push("sync");
  queueMicrotask(() => order.push("microtask"));
  Promise.resolve().then(() => order.push("reaction"));
  observed.order = order;
  globalThis.observed = observed;
})()
