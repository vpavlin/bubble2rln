// Runs the same inputs through the native verifier and the wasm one; their outputs must be
// byte-identical. Usage: node compare.js out/ ../core/test/vectors.json [more records.json...]
const fs = require('fs'), { execFileSync } = require('child_process');
const dir = process.argv[2];
const wasm = new WebAssembly.Module(fs.readFileSync(dir + '/bubble-verifier.wasm'));
if (WebAssembly.Module.imports(wasm).length) { console.error('FAIL: the verifier has imports'); process.exit(1); }
function runWasm(input) {
  const inst = new WebAssembly.Instance(wasm, {});
  if (inst.exports._initialize) inst.exports._initialize();
  const bytes = Buffer.from(input);
  const p = inst.exports.alloc(bytes.length);
  new Uint8Array(inst.exports.memory.buffer, p, bytes.length).set(bytes);
  const t = Date.now();
  const r = inst.exports.verify(p, bytes.length);
  const ms = Date.now() - t;
  const ptr = Number(r >> 32n), len = Number(r & 0xffffffffn);
  return [Buffer.from(inst.exports.memory.buffer, ptr, len).toString(), ms];
}
const runNative = (input) => execFileSync(dir + '/verify-native', { input }).toString().trim();
const cases = [];
for (const f of process.argv.slice(3)) for (const v of JSON.parse(fs.readFileSync(f))) {
  const base = { seed: v.seed, params: v.params, record: v.rec };
  cases.push(['vector ' + v.hash, base, v]);
  const t1 = structuredClone(base); t1.record.inputs[Math.floor(t1.record.inputs.length / 2)][1] ^= 1;
  cases.push(['tampered input', t1]);
  const t2 = structuredClone(base); t2.seed = 'ab' + base.seed.slice(2);
  cases.push(['other seed', t2]);
  const t3 = structuredClone(base); t3.record.digests.pop();
  cases.push(['dropped digestion', t3]);
}
cases.push(['garbage', '{"seed":'], ['empty', '{}']);
let bad = 0;
for (const [name, c, v] of cases) {
  const input = typeof c === 'string' ? c : JSON.stringify(c);
  const n = runNative(input), [w, ms] = runWasm(input);
  const o = JSON.parse(w);
  let ok = n === w;
  if (v) ok = ok && o.ok && o.hash === v.hash && o.ticks === v.ticks && o.digest.length === v.rec.digests.length;
  if (!v) ok = ok && !o.ok;
  if (!ok) bad++;
  console.log((ok ? 'ok  ' : 'FAIL') + ` ${name.padEnd(18)} ${ms} ms  ${o.ok ? 'won ticks=' + o.ticks + ' digest=' + o.digest.length : o.reason}`);
}
console.log(bad ? `${bad} FAILED` : `all ${cases.length} agree`);
process.exit(bad ? 1 : 0);
