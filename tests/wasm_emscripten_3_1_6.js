// emscripten 3.1.6's JavaScript library (Ubuntu 24.04's package), made to work with 64-bit pointers: tests/wasm.py uses it with that
// version only
mergeInto(LibraryManager.library, {
  $W64: { set: function(p, v) { p = Number(p); v = BigInt(v); HEAP32[p >> 2] = Number(v & BigInt(0xffffffff)) | 0; HEAP32[(p >> 2) + 1] = Number(v >> BigInt(32)); },
          get: function(p) { return HEAPU32[Number(p) >> 2]; } },
  environ_sizes_get__deps: ['$W64'],
  environ_sizes_get: function(a, b) { W64.set(a, 0); W64.set(b, 0); return 0; },
  environ_get: function(a, b) { return 0; },
  fd_write__deps: ['$SYSCALLS', '$FS', '$W64'],
  fd_write: function(fd, iov, n, out) { try { var s = SYSCALLS.getStreamFromFD(fd), t = 0; iov = Number(iov);
    for (var i = 0; i < Number(n); i++, iov += 16) { var l = W64.get(iov + 8); if (l) t += FS.write(s, HEAP8, W64.get(iov), l); } W64.set(out, t); return 0; } catch (e) { if (!e.errno) throw e; return e.errno; } },
  fd_read__deps: ['$SYSCALLS', '$FS', '$W64'],
  fd_read: function(fd, iov, n, out) { try { var s = SYSCALLS.getStreamFromFD(fd), t = 0; iov = Number(iov);
    for (var i = 0; i < Number(n); i++, iov += 16) { var l = W64.get(iov + 8), g = l ? FS.read(s, HEAP8, W64.get(iov), l) : 0; t += g; if (g < l) break; } W64.set(out, t); return 0; } catch (e) { if (!e.errno) throw e; return e.errno; } },
  fd_seek__deps: ['$SYSCALLS', '$FS', '$W64'],
  fd_seek: function(fd, at, from, out) { try { var s = SYSCALLS.getStreamFromFD(fd); FS.llseek(s, Number(at), from); W64.set(out, s.position);
    if (s.getdents && !Number(at) && from === 0) s.getdents = null; return 0; } catch (e) { if (!e.errno) throw e; return e.errno; } },
  time__deps: ['$W64'],
  time: function(p) { var r = BigInt(Math.floor(Date.now() / 1000)); if (Number(p)) W64.set(p, r); return r; },
  clock: function() { return performance.now() * 1000 | 0; },
  clock_gettime__deps: ['$W64'],
  clock_gettime: function(id, p) { var t = id ? performance.now() : Date.now(); W64.set(p, Math.floor(t / 1000)); W64.set(Number(p) + 8, Math.floor(t % 1000 * 1e6)); return 0; },
  $TM: { put: function(p, d, u) { p = Number(p) >> 2; var g = function(n) { return d['get' + (u ? 'UTC' : '') + n](); }, y = g('FullYear');
      [g('Seconds'), g('Minutes'), g('Hours'), g('Date'), g('Month'), y - 1900, g('Day'), Math.round((Date.UTC(y, g('Month'), g('Date')) - Date.UTC(y, 0, 1)) / 864e5), 0]
        .forEach(function(v, i) { HEAP32[p + i] = v; }); },
    make: function(p, u) { var a = HEAP32.subarray(Number(p) >> 2), v = [a[5] + 1900, a[4], a[3], a[2], a[1], a[0]];
      var d = u ? new Date(Date.UTC.apply(null, v)) : new (Function.prototype.bind.apply(Date, [null].concat(v))); TM.put(p, d, u); return BigInt(Math.floor(d.getTime() / 1000)); },
    date: function(p) { p = Number(p) >> 2; return new Date((HEAPU32[p] + HEAP32[p + 1] * 4294967296) * 1000); } },
  _gmtime_js__deps: ['$TM'],
  _gmtime_js: function(t, p) { TM.put(p, TM.date(t), 1); },
  _localtime_js__deps: ['$TM'],
  _localtime_js: function(t, p) { TM.put(p, TM.date(t), 0); },
  _mktime_js__deps: ['$TM'],
  _mktime_js: function(p) { return TM.make(p, 0); },
  _timegm_js__deps: ['$TM'],
  _timegm_js: function(p) { return TM.make(p, 1); },
  _tzset_js: function(zone, daylight, name) { },
  strftime: function(s, size, format, p) {             // (numbers only: no names of days and months)
    var a = HEAP32.subarray(Number(p) >> 2), two = function(n) { return ('0' + n).slice(-2); };
    var one = { Y: a[5] + 1900, y: two(a[5] % 100), m: two(a[4] + 1), d: two(a[3]), H: two(a[2]), M: two(a[1]), S: two(a[0]), j: ('00' + (a[7] + 1)).slice(-3), '%': '%' };
    var f = UTF8ToString(Number(format)).replace(/%F/g, '%Y-%m-%d').replace(/%T/g, '%H:%M:%S').replace(/%R/g, '%H:%M');
    f = f.replace(/%(.)/g, function(all, c) { return c in one ? one[c] : all; });
    if (f.length >= Number(size)) return BigInt(0);
    stringToUTF8(f, Number(s), Number(size)); return BigInt(f.length); },
  __call_sighandler: function(f, sig) { wasmTable.get(Number(f))(sig); },
  difftime: function(a, b) { return Number(a - b); },
  sysconf: function(n) { return n == 30 ? 16384 : 1; },
  emscripten_memcpy_big: function(d, a, n) { HEAPU8.copyWithin(Number(d), Number(a), Number(a) + Number(n)); return d; },
});
