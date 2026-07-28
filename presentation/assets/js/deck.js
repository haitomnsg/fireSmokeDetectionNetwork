/* =====================================================================
   Fire & Smoke Detection Network — deck runtime
     · scale-to-fit stage        · slide navigation + overview
     · ember particle field      · simulated OLED (1-bit, 128x64)
     · simulated web dashboard   · threshold gauges + buzzer cadence
   All simulations share one escalating scenario so the OLED, the
   dashboard and the gauges always agree with each other on screen.
   ===================================================================== */
(function () {
'use strict';

var deck    = document.getElementById('deck');
var slides  = Array.prototype.slice.call(document.querySelectorAll('.slide'));
var current = 0;

/* ------------------------------------------------------------------ *
 * Scale the fixed 1600x900 stage to whatever the projector gives us.
 * ------------------------------------------------------------------ */
function fit() {
  var s = Math.min(window.innerWidth / 1600, window.innerHeight / 900);
  deck.style.transform = 'translate(-50%,-50%) scale(' + s + ')';
}
window.addEventListener('resize', fit);
fit();

/* ------------------------------------------------------------------ *
 * Elements may declare their stagger via data-anim-delay.
 * ------------------------------------------------------------------ */
slides.forEach(function (sl) {
  sl.querySelectorAll('[data-anim-delay]').forEach(function (el) {
    el.style.transitionDelay = el.getAttribute('data-anim-delay');
  });
});

/* ------------------------------------------------------------------ *
 * Navigation
 * ------------------------------------------------------------------ */
var progress   = document.getElementById('progress');
var curNum     = document.getElementById('curNum');
var totNum     = document.getElementById('totNum');
var slideTitle = document.getElementById('slideTitle');

totNum.textContent = pad(slides.length);

function pad(n) { return (n < 10 ? '0' : '') + n; }

function show(i) {
  i = Math.max(0, Math.min(slides.length - 1, i));

  slides.forEach(function (sl) { sl.classList.remove('active'); });

  var sl = slides[i];
  void sl.offsetWidth;              // force reflow so CSS animations restart
  sl.classList.add('active');

  current = i;
  progress.style.width = ((i + 1) / slides.length * 100) + '%';
  curNum.textContent   = pad(i + 1);
  slideTitle.textContent = sl.getAttribute('data-title') || '';

  // title slide carries no footer furniture
  document.getElementById('chrome')
          .classList.toggle('bare', sl.classList.contains('no-chrome'));

  document.querySelectorAll('#ovGrid button').forEach(function (b, k) {
    b.classList.toggle('cur', k === i);
  });

  if (location.hash !== '#' + (i + 1)) {
    history.replaceState(null, '', '#' + (i + 1));
  }
}

function next() { show(current + 1); }
function prev() { show(current - 1); }

/* ---- keyboard ---- */
document.addEventListener('keydown', function (e) {
  if (e.key === 'Escape') {
    overview.classList.remove('show');
    help.classList.remove('show');
    return;
  }
  if (overview.classList.contains('show') &&
      ['ArrowRight','ArrowLeft',' ','PageDown','PageUp'].indexOf(e.key) > -1) return;

  switch (e.key) {
    case 'ArrowRight': case 'ArrowDown': case ' ': case 'PageDown':
      e.preventDefault(); next(); break;
    case 'ArrowLeft': case 'ArrowUp': case 'PageUp':
      e.preventDefault(); prev(); break;
    case 'Home': e.preventDefault(); show(0); break;
    case 'End':  e.preventDefault(); show(slides.length - 1); break;
    case 'o': case 'O':
      overview.classList.toggle('show'); break;
    case 'f': case 'F':
      if (!document.fullscreenElement) document.documentElement.requestFullscreen();
      else document.exitFullscreen();
      break;
    case '?': case '/':
      help.classList.toggle('show'); break;
  }
});

/* ---- click / tap zones (left third = back, rest = forward) ---- */
document.getElementById('stage').addEventListener('click', function (e) {
  if (e.target.closest('a,button,input')) return;
  if (e.clientX < window.innerWidth * 0.28) prev(); else next();
});

/* ---- touch swipe ---- */
var tx = 0, ty = 0;
document.addEventListener('touchstart', function (e) {
  tx = e.changedTouches[0].clientX; ty = e.changedTouches[0].clientY;
}, { passive: true });
document.addEventListener('touchend', function (e) {
  var dx = e.changedTouches[0].clientX - tx;
  var dy = e.changedTouches[0].clientY - ty;
  if (Math.abs(dx) > 60 && Math.abs(dx) > Math.abs(dy)) { dx < 0 ? next() : prev(); }
}, { passive: true });

/* ------------------------------------------------------------------ *
 * Overview grid  (press O)
 * ------------------------------------------------------------------ */
var overview = document.getElementById('overview');
var help     = document.getElementById('help');
var ovGrid   = document.getElementById('ovGrid');

slides.forEach(function (sl, i) {
  var b = document.createElement('button');
  b.innerHTML = '<i>' + pad(i + 1) + '</i><span>' +
                (sl.getAttribute('data-title') || '') + '</span>';
  b.addEventListener('click', function (ev) {
    ev.stopPropagation();
    show(i);
    overview.classList.remove('show');
  });
  ovGrid.appendChild(b);
});

/* ------------------------------------------------------------------ *
 * First-run hint
 * ------------------------------------------------------------------ */
var hint = document.getElementById('hint');
setTimeout(function () { hint.classList.add('gone'); }, 5200);
setTimeout(function () { if (hint.parentNode) hint.parentNode.removeChild(hint); }, 6600);

/* ------------------------------------------------------------------ *
 * Ember particle field on the cover
 * ------------------------------------------------------------------ */
(function embers() {
  var cv = document.getElementById('embers');
  if (!cv) return;
  var ctx = cv.getContext('2d');
  var W = 1600, H = 900;
  cv.width = W; cv.height = H;

  var parts = [];
  for (var i = 0; i < 90; i++) parts.push(spawn(true));

  function spawn(anywhere) {
    return {
      x: 300 + Math.random() * 1300,
      y: anywhere ? Math.random() * H : H + Math.random() * 120,
      r: 0.6 + Math.random() * 2.1,
      vy: -(0.25 + Math.random() * 0.85),
      vx: (Math.random() - 0.5) * 0.42,
      a: 0.15 + Math.random() * 0.65,
      life: 0,
      max: 300 + Math.random() * 420,
      hue: 18 + Math.random() * 22
    };
  }

  function frame() {
    ctx.clearRect(0, 0, W, H);
    for (var i = 0; i < parts.length; i++) {
      var p = parts[i];
      p.x += p.vx + Math.sin(p.life / 42) * 0.28;
      p.y += p.vy;
      p.life++;
      if (p.life > p.max || p.y < -20) { parts[i] = spawn(false); continue; }

      var fade = 1 - p.life / p.max;
      var flick = 0.72 + Math.sin(p.life / 6) * 0.28;
      ctx.beginPath();
      ctx.arc(p.x, p.y, p.r, 0, 6.2832);
      ctx.fillStyle = 'hsla(' + p.hue + ',100%,62%,' + (p.a * fade * flick) + ')';
      ctx.shadowBlur = 9;
      ctx.shadowColor = 'hsla(' + p.hue + ',100%,55%,.85)';
      ctx.fill();
    }
    ctx.shadowBlur = 0;
    requestAnimationFrame(frame);
  }
  frame();
})();

/* ==================================================================== *
 *  SHARED SIMULATION
 *  A 40 s scenario that escalates NODE_01 from normal to critical and
 *  back. Every live widget on the deck reads from this, so the OLED,
 *  the dashboard and the gauges never contradict each other.
 * ==================================================================== */
var sim = {
  t: 0,
  uptime: 0,
  nodes: [
    { id: 'NODE_01', smoke: 140, temperature: 29.0, humidity: 54, age: 2, online: true },
    { id: 'NODE_02', smoke: 105, temperature: 27.5, humidity: 58, age: 5, online: true }
  ]
};

function lvlOf(n) {
  if (!n.online) return 'OFFLINE';
  if (n.smoke >= 600 || n.temperature >= 60) return 'CRITICAL';
  if (n.smoke >= 300 || n.temperature >= 45) return 'WARNING';
  return 'NORMAL';
}

function worst() {
  var rank = { NORMAL: 0, WARNING: 1, CRITICAL: 2 }, w = 'NORMAL';
  sim.nodes.forEach(function (n) {
    if (!n.online) return;
    var s = lvlOf(n);
    if (rank[s] > rank[w]) w = s;
  });
  return w;
}

function jitter(v, amt) { return v + (Math.random() - 0.5) * amt; }

/* one tick per second of scenario time */
function tickSim() {
  sim.t = (sim.t + 1) % 40;
  sim.uptime++;

  var t = sim.t, n1 = sim.nodes[0], n2 = sim.nodes[1];

  if (t < 12) {                                   // calm
    n1.smoke = Math.round(jitter(150, 60));
    n1.temperature = +jitter(29.5, 1.6).toFixed(1);
  } else if (t < 22) {                            // smoke building
    var k = (t - 12) / 10;
    n1.smoke = Math.round(jitter(310 + k * 240, 50));
    n1.temperature = +jitter(46 + k * 9, 1.4).toFixed(1);
  } else if (t < 31) {                            // fire
    var c = (t - 22) / 9;
    n1.smoke = Math.round(Math.min(1000, jitter(640 + c * 250, 60)));
    n1.temperature = +jitter(62 + c * 9, 1.6).toFixed(1);
  } else {                                        // clearing
    var d = (t - 31) / 9;
    n1.smoke = Math.round(Math.max(90, jitter(620 - d * 500, 60)));
    n1.temperature = +jitter(58 - d * 28, 1.4).toFixed(1);
  }
  n1.humidity = Math.round(jitter(52, 6));
  n1.age = (sim.t % 20 < 4) ? (sim.t % 4) : (sim.t % 20) - 16 + 4;
  if (n1.age < 0) n1.age = 0;

  n2.smoke = Math.round(jitter(115, 50));
  n2.temperature = +jitter(27.8, 1.2).toFixed(1);
  n2.humidity = Math.round(jitter(58, 5));
  n2.age = (sim.t + 9) % 20;

  paintDashboard();
  paintGauges();
}
setInterval(tickSim, 1000);

/* ------------------------------------------------------------------ *
 * Simulated web dashboard (slide: Web dashboard)
 * ------------------------------------------------------------------ */
var dashGrid   = document.getElementById('dashGrid');
var dashBanner = document.getElementById('dashBanner');
var dashMeta   = document.getElementById('dashMeta');

function paintDashboard() {
  if (!dashGrid) return;

  var w = worst();
  dashBanner.textContent = w;
  dashBanner.className = 'banner' + (w === 'CRITICAL' ? ' crit' : w === 'WARNING' ? ' warn' : '');

  var online = sim.nodes.filter(function (n) { return n.online; }).length;
  dashMeta.textContent = 'Nodes online: ' + online + '/' + sim.nodes.length +
                         '  ·  Master uptime: ' + sim.uptime + 's';

  dashGrid.innerHTML = sim.nodes.map(function (n) {
    var st = lvlOf(n);
    return '<div class="card ' + st + '">' +
             '<h5>' + n.id + '<span class="pill">' + st + '</span></h5>' +
             '<div class="row"><span>Smoke</span><span>' + n.smoke + ' / 1000</span></div>' +
             '<div class="row"><span>Temperature</span><span>' + n.temperature.toFixed(1) + ' °C</span></div>' +
             '<div class="row"><span>Humidity</span><span>' + n.humidity + ' %</span></div>' +
             '<div class="row"><span>Last seen</span><span>' + n.age + 's ago</span></div>' +
           '</div>';
  }).join('');
}

/* ------------------------------------------------------------------ *
 * Threshold gauges (slide: Thresholds)
 * ------------------------------------------------------------------ */
var smokeNeedle = document.getElementById('smokeNeedle');
var tempNeedle  = document.getElementById('tempNeedle');
var smokeVal    = document.getElementById('smokeVal');
var tempVal     = document.getElementById('tempVal');

function paintGauges() {
  if (!smokeNeedle) return;
  var n = sim.nodes[0];

  var sx = Math.max(6, Math.min(614, n.smoke / 1000 * 620));
  var tx = Math.max(6, Math.min(614, n.temperature / 100 * 620));

  smokeNeedle.setAttribute('transform', 'translate(' + sx + ',0)');
  tempNeedle.setAttribute('transform',  'translate(' + tx + ',0)');
  smokeVal.textContent = n.smoke;
  tempVal.textContent  = n.temperature.toFixed(1) + '°';

  var col = { NORMAL: '#35d17f', WARNING: '#f5c518', CRITICAL: '#ff3b30' }[lvlOf(n)];
  [smokeNeedle, tempNeedle].forEach(function (g) {
    g.querySelector('line').setAttribute('stroke', col);
    g.querySelector('polygon').setAttribute('fill', col);
    g.querySelector('text').setAttribute('fill', col);
  });
}

/* ------------------------------------------------------------------ *
 * Buzzer cadence strips (slide: Alert system)
 * Marquee the real ON/OFF pattern so the rhythm is visible.
 *   WARNING  : 200 ms on / 1800 ms off
 *   CRITICAL : 400 ms on / 200 ms off
 * One cell = 100 ms.
 * ------------------------------------------------------------------ */
(function cadence() {
  var strips = document.querySelectorAll('[data-cadence]');
  if (!strips.length) return;

  var CELLS = 44;
  var patterns = {
    normal: function () { return false; },
    warn:   function (i) { return (i % 20) < 2; },   // 200 on, 1800 off
    crit:   function (i) { return (i % 6)  < 4; }    // 400 on, 200 off
  };

  strips.forEach(function (strip) {
    var kind = strip.getAttribute('data-cadence');
    strip.dataset.offset = '0';
    for (var i = 0; i < CELLS; i++) {
      var b = document.createElement('i');
      b.style.flex = '1';
      strip.appendChild(b);
    }
  });

  function paint() {
    strips.forEach(function (strip) {
      var kind = strip.getAttribute('data-cadence');
      var off  = +strip.dataset.offset;
      var fn   = patterns[kind];
      var cls  = kind === 'crit' ? 'c-crit' : kind === 'warn' ? 'c-warn' : '';
      Array.prototype.forEach.call(strip.children, function (b, i) {
        b.className = fn(i + off) ? ('on ' + cls) : '';
      });
      strip.dataset.offset = (off + 1) % 10000;
    });
  }
  paint();
  setInterval(paint, 100);
})();

/* ------------------------------------------------------------------ *
 * Simulated SSD1306 — a true 1-bit 128x64 render of the three screens
 * driven by oled_manager.cpp, including the OLED_TOP_OFFSET shim.
 * ------------------------------------------------------------------ */
(function oled() {
  var cv = document.getElementById('oledCanvas');
  if (!cv) return;
  var ctx = cv.getContext('2d', { willReadFrequently: true });

  var TOP    = 5;                     // OLED_TOP_OFFSET from config.h
  var screen = 0;                     // 0 summary · 1 node detail · 2 banner
  var cursor = 0;                     // which node the detail screen shows

  function Y(v) { return v + TOP; }

  /* Adafruit's built-in 5x7 glyphs are effectively 1px strokes in a 6x8
     cell — proportionally much heavier than Courier at the same size, so
     we render bold to survive the 1-bit threshold below. */
  function text(s, x, y, size) {
    ctx.fillStyle = '#fff';
    ctx.textBaseline = 'top';
    ctx.font = 'bold ' + (size === 2 ? '15px' : '8px') +
               ' "Courier New", Courier, monospace';
    ctx.fillText(s, x, y);
  }

  function line(x1, y1, x2, y2) {
    ctx.fillStyle = '#fff';
    ctx.fillRect(x1, y1, x2 - x1 + 1, 1);
  }

  /* screen 0 — system summary */
  function drawSummary() {
    text('FIRE MONITOR', 0, Y(0), 1);
    line(0, Y(10), 127, Y(10));
    var online = sim.nodes.filter(function (n) { return n.online; }).length;
    text('Nodes : ' + online + '/' + sim.nodes.length, 0, Y(16), 1);
    text('AP IP : 192.168.4.1', 0, Y(28), 1);
    text(worst(), 0, Y(42), 2);
  }

  /* screen 1 — per-node detail */
  function drawNode() {
    if (cursor >= sim.nodes.length) cursor = 0;
    var n = sim.nodes[cursor];
    text('NODE: ' + n.id, 0, Y(0), 1);
    line(0, Y(10), 127, Y(10));
    text('Smoke : ' + n.smoke,                      0, Y(15), 1);
    text('Temp  : ' + n.temperature.toFixed(1) + ' C', 0, Y(27), 1);
    text('Humid : ' + n.humidity + ' %',            0, Y(39), 1);
    text('State : ' + lvlOf(n),                     0, Y(51), 1);
  }

  /* screen 2 — alert banner */
  function drawBanner() {
    var w = worst();
    if (w === 'NORMAL') {
      text('All clear.', 0, Y(0), 1);
      text('No active alerts.', 0, Y(24), 1);
      return;
    }
    text(w === 'CRITICAL' ? '!! FIRE' : 'WARNING', 0, Y(6), 2);
    var ids = sim.nodes.filter(function (n) {
      return n.online && lvlOf(n) !== 'NORMAL';
    }).map(function (n) { return n.id; }).join(' ');
    text(ids, 0, Y(40), 1);
  }

  /* snap every pixel to pure black or pure white — a real OLED has no greys */
  function threshold() {
    var img = ctx.getImageData(0, 0, 128, 64), d = img.data;
    for (var i = 0; i < d.length; i += 4) {
      var lum = (d[i] * 0.299 + d[i + 1] * 0.587 + d[i + 2] * 0.114) * (d[i + 3] / 255);
      var on  = lum > 62;
      d[i] = on ? 226 : 0;
      d[i + 1] = on ? 244 : 0;
      d[i + 2] = on ? 255 : 0;
      d[i + 3] = 255;
    }
    ctx.putImageData(img, 0, 0);
  }

  function render() {
    ctx.fillStyle = '#000';
    ctx.fillRect(0, 0, 128, 64);
    if (screen === 0) drawSummary();
    else if (screen === 1) drawNode();
    else drawBanner();
    threshold();
  }

  /* rotate exactly the way rotateScreens() does: the node-detail screen
     is held until every node has been shown once. */
  function rotate() {
    render();
    if (screen === 1 && sim.nodes.length > 1 && cursor < sim.nodes.length) {
      cursor++;
      if (cursor < sim.nodes.length) return;   // stay on node detail
    }
    if (screen === 1) cursor = 0;
    screen = (screen + 1) % 3;
  }

  render();
  setInterval(rotate, 4000);        // OLED_ROTATE_MS
  setInterval(render, 1000);        // keep live values fresh between rotations
})();

/* ------------------------------------------------------------------ *
 * Boot
 * ------------------------------------------------------------------ */
paintDashboard();
paintGauges();

var start = parseInt((location.hash || '#1').slice(1), 10);
show(isNaN(start) ? 0 : start - 1);

})();
