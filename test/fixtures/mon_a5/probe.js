function readKeys() {
  const marker = "🌊"; return [navigator.userAgent, navigator.missingA5, navigator.hardwareConcurrency];
}
function runProbe() {
  return readKeys();
}
runProbe();
