/* Turtle Tactics - relaxed one-level kelp munching arcade swim. */
(function () {
  const TT = window.TT;
  const C = TT.C;
  const px = TT.px;
  const text = px.drawText;

  const VW = 480;
  const VH = 270;

  const canvas = document.getElementById('game');
  const ctx = canvas.getContext('2d');
  ctx.imageSmoothingEnabled = false;

  const world = TT.createLevel();
  const WORLD_W = world.width;
  const WORLD_H = world.height;

  const clamp = (v, lo, hi) => (v < lo ? lo : v > hi ? hi : v);
  const rand = (a, b) => a + Math.random() * (b - a);

  const game = {
    state: 'title',
    time: 0,
    runTime: 0,
    score: 0,
    hearts: 3,
    maxHearts: 3,
    eaten: 0,
    totalKelp: world.kelp.length,
    player: { x: 72, y: 252, vx: 0, vy: 0, facing: 1, chew: 0, invuln: 0, trail: 0 },
    cam: { x: 0, y: 101 },
    kelp: [],
    jellies: [],
    particles: [],
    bubbles: [],
    popups: [],
    motes: [],
    titleBubbles: [],
    combo: 0,
    comboTimer: 0,
    flash: 0,
    shake: 0
  };
  TT.game = game;

  for (let i = 0; i < 42; i++) {
    game.motes.push({
      x: Math.random() * VW,
      y: Math.random() * VH,
      s: 1 + Math.random() * 1.4,
      v: 3 + Math.random() * 9,
      a: 0.08 + Math.random() * 0.2,
      phase: Math.random() * 6.28
    });
  }

  function makeGlow(stops, size) {
    const c = document.createElement('canvas');
    c.width = size;
    c.height = size;
    const gc = c.getContext('2d');
    const grad = gc.createRadialGradient(size / 2, size / 2, 0, size / 2, size / 2, size / 2);
    stops.forEach((s) => grad.addColorStop(s[0], s[1]));
    gc.fillStyle = grad;
    gc.fillRect(0, 0, size, size);
    return c;
  }

  const glowLime = makeGlow([[0, 'rgba(203,232,106,0.34)'], [0.55, 'rgba(203,232,106,0.10)'], [1, 'rgba(203,232,106,0)']], 64);
  const glowRose = makeGlow([[0, 'rgba(233,178,194,0.30)'], [0.55, 'rgba(201,114,142,0.09)'], [1, 'rgba(201,114,142,0)']], 76);
  const glowGold = makeGlow([[0, 'rgba(240,165,74,0.42)'], [0.45, 'rgba(240,165,74,0.14)'], [1, 'rgba(240,165,74,0)']], 190);

  function glow(sprite, x, y, w, h) {
    ctx.drawImage(sprite, Math.round(x - w / 2), Math.round(y - h / 2), w, h);
  }

  const waterGrad = ctx.createLinearGradient(0, 0, 0, VH);
  waterGrad.addColorStop(0, '#16303e');
  waterGrad.addColorStop(0.45, '#1f4254');
  waterGrad.addColorStop(1, '#2a5468');

  const keys = Object.create(null);

  function readInput() {
    let x = 0;
    let y = 0;
    if (keys.arrowleft || keys.a) x -= 1;
    if (keys.arrowright || keys.d) x += 1;
    if (keys.arrowup || keys.w) y -= 1;
    if (keys.arrowdown || keys.s) y += 1;
    if (x && y) {
      x *= Math.SQRT1_2;
      y *= Math.SQRT1_2;
    }
    return { x, y };
  }

  const muteBtn = document.getElementById('mute');

  function syncMuteButton() {
    if (!muteBtn) return;
    muteBtn.textContent = TT.audio.muted ? 'Sound: Off' : 'Sound: On';
    muteBtn.setAttribute('aria-pressed', String(TT.audio.muted));
  }

  function toggleMute() {
    TT.audio.init();
    TT.audio.toggle();
    TT.audio.click();
    syncMuteButton();
  }

  function handleEnter() {
    TT.audio.init();
    if (game.state === 'title') {
      TT.audio.start();
      beginRun();
    } else if (game.state === 'gameover') {
      TT.audio.start();
      beginRun();
    } else if (game.state === 'complete') {
      TT.audio.replay();
      beginRun();
    }
  }

  window.addEventListener('keydown', (e) => {
    const k = e.key.toLowerCase();
    if (k === 'arrowleft' || k === 'arrowright' || k === 'arrowup' || k === 'arrowdown' || k === ' ' || k === 'enter') {
      e.preventDefault();
    }
    if (!keys[k]) {
      TT.audio.init();
      if (k === 'enter') handleEnter();
      if (k === 'm') toggleMute();
    }
    keys[k] = true;
  });

  window.addEventListener('keyup', (e) => {
    keys[e.key.toLowerCase()] = false;
  });

  window.addEventListener('blur', () => {
    for (const k in keys) keys[k] = false;
  });

  if (muteBtn) muteBtn.addEventListener('click', toggleMute);

  canvas.addEventListener('pointerdown', () => {
    TT.audio.init();
    canvas.focus();
    if (game.state !== 'playing') handleEnter();
  });

  function beginRun() {
    game.score = 0;
    game.hearts = game.maxHearts;
    game.eaten = 0;
    game.combo = 0;
    game.comboTimer = 0;
    game.flash = 0;
    game.shake = 0;
    game.runTime = 0;
    game.particles.length = 0;
    game.bubbles.length = 0;
    game.popups.length = 0;
    game.kelp = world.kelp.map((k) => ({ ...k, alive: true }));
    game.jellies = world.jellies.map((j) => ({ ...j, x: j.baseX, y: j.baseY }));
    const p = game.player;
    p.x = 72;
    p.y = 252;
    p.vx = 0;
    p.vy = 0;
    p.facing = 1;
    p.chew = 0;
    p.invuln = 0;
    p.trail = 0;
    game.cam.x = 0;
    game.cam.y = clamp(252 - VH * 0.56, 0, WORLD_H - VH);
    game.state = 'playing';
  }

  function spawnBubble(x, y, r) {
    game.bubbles.push({
      x,
      y,
      r: r || rand(1, 2.6),
      vy: -rand(14, 32),
      wob: Math.random() * 6.28,
      age: 0,
      life: rand(2.4, 4.6)
    });
  }

  function addPopup(x, y, label) {
    game.popups.push({ x, y, label, life: 0.9, max: 0.9 });
  }

  function updatePlayer(dt, input) {
    const p = game.player;
    const accel = 560;

    p.vx += input.x * accel * dt;
    p.vy += input.y * accel * 0.76 * dt;
    p.vx -= p.vx * (input.x ? 4.6 : 5.4) * dt;
    p.vy -= p.vy * (input.y ? 5.0 : 5.8) * dt;

    p.vx = clamp(p.vx, -126, 126);
    p.vy = clamp(p.vy, -102, 102);

    p.x += p.vx * dt;
    p.y += p.vy * dt;

    if (Math.abs(p.vx) > 6) p.facing = p.vx > 0 ? 1 : -1;

    if (p.x < 18) { p.x = 18; p.vx *= 0.25; }
    if (p.x > WORLD_W - 28) { p.x = WORLD_W - 28; p.vx *= 0.25; }
    if (p.y < 28) { p.y = 28; p.vy *= 0.25; }
    if (p.y > 392) { p.y = 392; p.vy *= 0.25; }

    if (p.invuln > 0) p.invuln = Math.max(0, p.invuln - dt);
    if (p.chew > 0) p.chew = Math.max(0, p.chew - dt);
  }

  function updateJellies() {
    const t = game.time;
    for (const j of game.jellies) {
      j.x = j.baseX + Math.sin(t * 0.42 + j.phase) * j.drift;
      j.y = j.baseY + Math.sin((t * Math.PI * 2) / j.period + j.phase) * j.bob;
    }
  }

  function eatKelp(k) {
    const p = game.player;
    k.alive = false;
    game.score += 10;
    game.eaten += 1;
    game.combo = Math.min(game.combo + 1, 8);
    game.comboTimer = 2.4;
    p.chew = 0.38;
    TT.audio.bite(game.combo - 1);
    addPopup(k.x, k.y - 26, '+10');

    for (let i = 0; i < 10; i++) {
      game.particles.push({
        x: k.x,
        y: k.y - 12,
        vx: rand(-80, 80),
        vy: rand(-70, 40),
        life: rand(0.35, 0.7),
        max: 0.7,
        size: i % 3 === 0 ? 3 : 2,
        color: i % 3 === 0 ? C.limePale : C.lime,
        kind: 'chip'
      });
    }
    for (let i = 0; i < 5; i++) spawnBubble(k.x + rand(-12, 12), k.y - rand(4, 20), rand(1, 2.4));
    game.particles.push({ x: k.x, y: k.y - 12, vx: 0, vy: 0, life: 0.34, max: 0.34, size: 2, color: C.limePale, kind: 'ring' });
  }

  function checkPickups() {
    const p = game.player;
    const mx = p.x + p.facing * 13;
    const my = p.y + 1;
    for (const k of game.kelp) {
      if (!k.alive) continue;
      const dx = mx - k.x;
      const dy = my - (k.y - 12);
      if (dx * dx + dy * dy < 20 * 20) eatKelp(k);
    }
  }

  function damage(j) {
    const p = game.player;
    game.hearts -= 1;
    game.flash = 1;
    game.shake = 1;
    p.invuln = 1.7;
    game.combo = 0;
    game.comboTimer = 0;
    TT.audio.hit();

    const dx = p.x - j.x;
    const dy = p.y - j.y;
    const len = Math.hypot(dx, dy) || 1;
    p.vx = (dx / len) * 190;
    p.vy = (dy / len) * 170;

    for (let i = 0; i < 14; i++) {
      game.particles.push({
        x: p.x,
        y: p.y,
        vx: rand(-90, 90),
        vy: rand(-90, 90),
        life: rand(0.3, 0.7),
        max: 0.7,
        size: 2,
        color: i % 2 ? C.heart : C.rosePale,
        kind: 'chip'
      });
    }

    if (game.hearts <= 0) {
      game.hearts = 0;
      game.state = 'gameover';
      TT.audio.gameOver();
    }
  }

  function checkHazards() {
    const p = game.player;
    if (p.invuln > 0) return;
    for (const j of game.jellies) {
      const dx = p.x - j.x;
      const dy = p.y - j.y;
      const rr = 15 + 5 * j.size;
      if (dx * dx + dy * dy < rr * rr) {
        damage(j);
        return;
      }
    }
  }

  function checkExit() {
    if (game.player.x > world.exit.triggerX) complete();
  }

  function complete() {
    if (game.state !== 'playing') return;
    game.state = 'complete';
    TT.audio.finish();
    for (let i = 0; i < 34; i++) {
      game.particles.push({
        x: world.exit.x + rand(-46, 46),
        y: world.exit.y + rand(-70, 60),
        vx: rand(-50, 50),
        vy: rand(-90, -10),
        life: rand(0.7, 1.7),
        max: 1.7,
        size: i % 4 === 0 ? 3 : 2,
        color: i % 3 === 0 ? C.gold : i % 3 === 1 ? C.cream : C.foam,
        kind: 'chip'
      });
    }
  }

  function updateAmbient(dt) {
    for (const v of world.vents) {
      if (Math.random() < v.rate * dt) spawnBubble(v.x + rand(-9, 9), v.y, rand(1, 2.2));
    }
    const p = game.player;
    const speed = Math.hypot(p.vx, p.vy);
    p.trail -= dt;
    if (p.trail <= 0) {
      p.trail = 0.15;
      if (speed > 24) spawnBubble(p.x - p.facing * 9, p.y + 2, rand(1, 2.1));
    }
  }

  function updateBubbles(dt) {
    for (let i = game.bubbles.length - 1; i >= 0; i--) {
      const b = game.bubbles[i];
      b.age += dt;
      b.y += b.vy * dt;
      b.x += Math.sin(b.age * 2.2 + b.wob) * 9 * dt;
      if (b.age > b.life || b.y < -20) game.bubbles.splice(i, 1);
    }
  }

  function updateParticles(dt) {
    for (let i = game.particles.length - 1; i >= 0; i--) {
      const p = game.particles[i];
      p.life -= dt;
      if (p.life <= 0) {
        game.particles.splice(i, 1);
        continue;
      }
      if (p.kind === 'chip') {
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.vx -= p.vx * 2.2 * dt;
        p.vy -= p.vy * 2.2 * dt;
        p.vy -= 12 * dt;
      }
    }
  }

  function updatePopups(dt) {
    for (let i = game.popups.length - 1; i >= 0; i--) {
      const p = game.popups[i];
      p.life -= dt;
      p.y -= 34 * dt;
      if (p.life <= 0) game.popups.splice(i, 1);
    }
  }

  function updateCamera(dt) {
    const p = game.player;
    const tx = clamp(p.x - VW * 0.38, 0, WORLD_W - VW);
    const ty = clamp(p.y - VH * 0.56, 0, WORLD_H - VH);
    game.cam.x += (tx - game.cam.x) * Math.min(1, 5.5 * dt);
    game.cam.y += (ty - game.cam.y) * Math.min(1, 3.4 * dt);
  }

  function updateTitleBubbles(dt) {
    if (game.state === 'title' && Math.random() < dt * 5) {
      game.titleBubbles.push({
        x: rand(24, VW - 24),
        y: VH + 8,
        r: rand(1, 2.4),
        v: rand(9, 22),
        phase: Math.random() * 6.28
      });
    }
    for (let i = game.titleBubbles.length - 1; i >= 0; i--) {
      const b = game.titleBubbles[i];
      b.y -= b.v * dt;
      b.x += Math.sin(game.time * 1.5 + b.phase) * 5 * dt;
      if (b.y < 6) game.titleBubbles.splice(i, 1);
    }
  }

  function update(dt, input) {
    game.time += dt;
    game.flash = Math.max(0, game.flash - dt * 2.6);
    game.shake = Math.max(0, game.shake - dt * 2.4);
    updateTitleBubbles(dt);

    if (game.state === 'playing') {
      game.runTime += dt;
      updatePlayer(dt, input);
      updateJellies();
      checkPickups();
      checkHazards();
      checkExit();
      updateAmbient(dt);
      updateBubbles(dt);
      updateParticles(dt);
      updatePopups(dt);
      updateCamera(dt);
      if (game.comboTimer > 0) {
        game.comboTimer -= dt;
        if (game.comboTimer <= 0) game.combo = 0;
      }
    } else {
      updateBubbles(dt * 0.5);
      updateParticles(dt * 0.5);
      updatePopups(dt * 0.6);
      updateCamera(dt * 0.6);
    }
  }

  /* Test hooks: run the real simulation with a given input for verification. */
  TT.sim = function (frames, input) {
    const step = 1 / 60;
    const held = input || { x: 0, y: 0 };
    for (let i = 0; i < frames; i++) update(step, held);
  };

  /* Advance the real update+render once per call; used for local verification
     when the browser throttles animation frames on a background tab. */
  TT.step = function (frames, dt) {
    const step = dt || 1 / 60;
    const input = readInput();
    for (let i = 0; i < (frames || 1); i++) update(step, input);
    render();
    return TT.readState();
  };

  TT.readState = function () {
    const p = game.player;
    return {
      state: game.state,
      score: game.score,
      hearts: game.hearts,
      eaten: game.eaten,
      totalKelp: game.totalKelp,
      x: Math.round(p.x),
      y: Math.round(p.y),
      invuln: Number(p.invuln.toFixed(2))
    };
  };

  function drawKelpStalk(sx, baseY, height, phase, stalkColor, leafColor, thick) {
    const segs = Math.max(4, Math.round(height / 20));
    let cx = sx;
    let cy = baseY;
    for (let i = 0; i < segs; i++) {
      const t = i / segs;
      const sway = Math.sin(game.time * 0.85 + phase + t * 2.4) * (3 + 10 * t);
      const nx = sx + sway;
      const ny = baseY - (height * (i + 1)) / segs;
      px.line(ctx, cx, cy, nx, ny, stalkColor, thick || 2);
      if (i % 2 === 0 && i > 0) {
        const dir = i % 4 === 0 ? 1 : -1;
        px.ellipse(ctx, nx + dir * 5, ny + 1, 5, 2, leafColor);
      }
      cx = nx;
      cy = ny;
    }
  }

  function drawShafts(cam) {
    const offX = cam.x * 0.22;
    for (const s of world.shafts) {
      const x = s.x - offX;
      if (x < -140 || x > VW + 140) continue;
      const grad = ctx.createLinearGradient(x, 0, x, VH);
      grad.addColorStop(0, 'rgba(198,234,220,0.06)');
      grad.addColorStop(1, 'rgba(198,234,220,0.012)');
      ctx.fillStyle = grad;
      ctx.beginPath();
      ctx.moveTo(x, -16);
      ctx.lineTo(x + s.w, -16);
      ctx.lineTo(x + s.w + s.lean, VH + 12);
      ctx.lineTo(x + s.lean * 0.7, VH + 12);
      ctx.closePath();
      ctx.fill();
    }
  }

  function drawFarLayer(cam) {
    const offX = cam.x * 0.34;
    const offY = cam.y * 0.34;
    for (const k of world.farKelp) {
      const x = k.x - offX;
      if (x < -70 || x > VW + 70) continue;
      drawKelpStalk(x, k.y - offY, k.h, k.phase, '#234752', '#2a5661', 3);
    }
  }

  function drawMidLayer(cam) {
    const offX = cam.x * 0.62;
    const offY = cam.y * 0.62;
    for (const k of world.midKelp) {
      const x = k.x - offX;
      if (x < -70 || x > VW + 70) continue;
      drawKelpStalk(x, k.y - offY, k.h, k.phase, '#31575a', '#3a635a', 2);
    }
  }

  function drawFloor() {
    const cam = game.cam;
    ctx.fillStyle = '#2b504b';
    ctx.fillRect(0, 408, WORLD_W, WORLD_H - 408);
    ctx.fillStyle = '#213b3a';
    ctx.fillRect(0, 424, WORLD_W, WORLD_H - 424);
    for (const r of world.floor) {
      if (r.x + r.rx < cam.x - 20 || r.x - r.rx > cam.x + VW + 20) continue;
      px.ellipse(ctx, r.x, r.y, r.rx, r.ry, '#35574f');
      px.ellipse(ctx, r.x - r.rx * 0.2, r.y - r.ry * 0.35, r.rx * 0.55, r.ry * 0.45, '#40635a');
    }
  }

  function drawNearDecor() {
    const cam = game.cam;
    for (const l of world.ledges) {
      if (l.x + l.rx < cam.x - 40 || l.x - l.rx > cam.x + VW + 40) continue;
      px.ellipse(ctx, l.x, l.y, l.rx, l.ry, '#24403f');
      px.ellipse(ctx, l.x, l.y - 4, l.rx * 0.88, l.ry * 0.66, '#2f514c');
    }
    for (const k of world.nearKelp) {
      if (k.x < cam.x - 70 || k.x > cam.x + VW + 70) continue;
      const stalk = k.tone > 0.6 ? '#45645c' : '#3d5a54';
      const leaf = k.tone > 0.6 ? '#4d7259' : '#446551';
      drawKelpStalk(k.x, k.y, k.h, k.phase, stalk, leaf, 2);
    }
  }

  function drawPickups() {
    const cam = game.cam;
    for (const k of game.kelp) {
      if (k.x < cam.x - 50 || k.x > cam.x + VW + 50) continue;
      const sway = Math.sin(game.time * 1.5 + k.phase) * 3;

      if (!k.alive) {
        ctx.globalAlpha = 0.4;
        px.line(ctx, k.x, k.y, k.x + 1, k.y - 5, C.limeDeep, 2);
        px.ellipse(ctx, k.x + 1, k.y - 6, 4, 2, C.olive);
        ctx.globalAlpha = 1;
        continue;
      }

      const s = k.size;
      glow(glowLime, k.x + sway * 0.6, k.y - 15 * s, 58, 58);

      px.line(ctx, k.x, k.y, k.x + sway, k.y - 14 * s, C.limeDeep, 2);
      px.line(ctx, k.x + sway, k.y - 14 * s, k.x + sway * 1.5, k.y - 24 * s, C.lime, 2);

      px.ellipse(ctx, k.x + sway * 0.7 - 6, k.y - 10 * s, 6, 3, C.limeDeep);
      px.ellipse(ctx, k.x + sway * 0.7 + 6, k.y - 13 * s, 6, 3, C.lime);
      px.ellipse(ctx, k.x + sway * 1.2 - 6, k.y - 19 * s, 5, 2, C.lime);
      px.ellipse(ctx, k.x + sway * 1.2 + 6, k.y - 17 * s, 5, 2, C.limePale);
      px.ellipse(ctx, k.x + sway * 1.5, k.y - 25 * s, 3, 3, C.limePale);

      const spark = (Math.sin(game.time * 2.6 + k.phase) + 1) * 0.5;
      if (spark > 0.62) {
        ctx.fillStyle = C.cream;
        ctx.fillRect(Math.round(k.x + sway * 1.5 + 7), Math.round(k.y - 27 * s), 1, 1);
        ctx.fillRect(Math.round(k.x + sway * 1.5 - 9), Math.round(k.y - 21 * s), 1, 1);
      }
    }
  }

  function drawPaddle(x1, y1, x2, y2, color, thick) {
    px.line(ctx, x1, y1, x2, y2, C.ink, thick + 2);
    px.line(ctx, x1, y1, x2, y2, color, thick);
  }

  /* Player turtle: the same domed shell and head as the title screen,
     drawn small enough to swim and turn. */
  function drawTurtle() {
    const p = game.player;
    const t = game.time;
    const bob = Math.sin(t * 2.3 + 0.5) * 1.2;
    const speed = Math.hypot(p.vx, p.vy);
    const flap = Math.sin(t * (speed > 26 ? 7.5 : 3.2));

    ctx.save();
    ctx.translate(Math.round(p.x), Math.round(p.y + bob));
    ctx.scale(p.facing, 1);
    if (p.invuln > 0 && Math.floor(p.invuln * 12) % 2 === 0) ctx.globalAlpha = 0.35;

    // dark halo keeps the turtle apart from the kelp behind it
    px.ellipse(ctx, -2, 1, 16, 12, 'rgba(6,16,24,0.55)');

    // far flipper, tail and rear flipper sit behind the shell
    drawPaddle(-10, -4, -20, -12 + flap * 2, C.skinDark, 3);
    px.line(ctx, -13, 3, -19, 6, C.carapaceDark, 3);
    drawPaddle(-9, 3, -18, 8 + flap * 2, C.skinDark, 4);

    // carapace: ink rim, dark edge, then the domed plate colour
    px.ellipse(ctx, -2, 0, 14, 11, C.ink);
    px.ellipse(ctx, -2, 1, 13, 10, C.carapaceDark);
    px.ellipse(ctx, -2, 0, 12, 9, C.carapace);
    px.ellipse(ctx, -6, -4, 6, 3, C.carapaceLight);

    // scute grooves and the cream plastron under the shell
    ctx.fillStyle = C.carapaceDark;
    ctx.fillRect(-6, -7, 1, 7);
    ctx.fillRect(3, -7, 1, 8);
    ctx.fillRect(-11, -1, 19, 1);
    ctx.fillStyle = C.carapaceLight;
    ctx.fillRect(-8, -8, 6, 1);
    px.ellipse(ctx, -2, 7, 9, 3, C.ink);
    px.ellipse(ctx, -2, 6, 7.5, 2, C.sand);

    // neck, domed head, brow light
    px.ellipse(ctx, 12, 1, 5, 4, C.ink);
    px.ellipse(ctx, 12, 1, 4, 3, C.skin);
    px.ellipse(ctx, 16, -1, 7, 6, C.ink);
    px.ellipse(ctx, 16, -1, 6, 5, C.skin);
    px.ellipse(ctx, 14, -3, 3, 2, '#95d6b3');

    // eye, pale beak and mouth
    ctx.fillStyle = C.ink;
    ctx.fillRect(15, -4, 3, 3);
    ctx.fillStyle = C.cream;
    ctx.fillRect(15, -4, 1, 1);
    ctx.fillRect(19, 1, 3, 3);
    ctx.fillStyle = C.ember;
    ctx.fillRect(16, 4, 5, 1);

    if (p.chew > 0) {
      ctx.fillStyle = C.ember;
      ctx.fillRect(16, 3, 6, 3);
      ctx.fillStyle = C.cream;
      ctx.fillRect(16, 3, 6, 1);
    }

    // near front flipper paddles in front of the shell
    drawPaddle(2, 5, 6 + flap * 0.8, 13 + flap * 2, C.skin, 4);

    ctx.restore();
  }

  function drawJellies() {
    const t = game.time;
    for (const j of game.jellies) {
      if (j.x < game.cam.x - 60 || j.x > game.cam.x + VW + 60) continue;
      const s = j.size;
      const pulse = Math.sin(t * 1.9 + j.phase);
      const cx = j.x;
      const cy = j.y + pulse * 1.2;

      glow(glowRose, cx, cy, 76 * s, 76 * s);

      for (let i = -2; i <= 2; i++) {
        let tx = cx + i * 4 * s;
        let ty = cy + 5 * s;
        for (let seg = 0; seg < 4; seg++) {
          const nx = tx + Math.sin(t * 2.1 + j.phase + seg * 0.9 + i) * 2.6 * s;
          const ny = ty + 6 * s;
          px.line(ctx, tx, ty, nx, ny, i % 2 ? C.rosePale : C.rose, 1);
          tx = nx;
          ty = ny;
        }
      }

      px.ellipse(ctx, cx, cy + 1, 10 * s, 8 * s, C.roseDeep);
      px.ellipse(ctx, cx, cy + 1, 9 * s, 7 * s, C.rose);
      px.ellipse(ctx, cx, cy + 2, 6.5 * s, 4.5 * s, C.rosePale);
      px.ellipse(ctx, cx - 3 * s, cy - 2 * s, 2 * s, 1.5 * s, '#fbe4ea');
      px.ellipse(ctx, cx, cy + 6 * s, 7 * s, 2 * s, C.roseDeep);
    }
  }

  function drawExitArch() {
    const ex = world.exit.x;
    const ey = world.exit.y;
    const t = game.time;

    glow(glowGold, ex, ey - 6, 214, 214);

    ctx.fillStyle = 'rgba(242,230,200,0.07)';
    ctx.fillRect(ex - 32, ey - 58, 64, 112);

    px.ellipse(ctx, ex - 56, ey, 20, 78, '#1d3b3c');
    px.ellipse(ctx, ex - 56, ey - 6, 16, 70, '#35605a');
    px.ellipse(ctx, ex + 56, ey, 20, 78, '#1d3b3c');
    px.ellipse(ctx, ex + 56, ey - 6, 16, 70, '#35605a');
    px.ellipse(ctx, ex, ey - 62, 62, 24, '#1d3b3c');
    px.ellipse(ctx, ex, ey - 64, 56, 19, '#3a655d');

    px.ellipse(ctx, ex - 44, ey + 46, 10, 6, C.roseDeep);
    px.ellipse(ctx, ex - 42, ey + 44, 7, 4, C.rose);
    px.ellipse(ctx, ex + 46, ey - 26, 8, 5, C.roseDeep);
    px.ellipse(ctx, ex + 48, ey - 24, 5, 3, C.rosePale);
    px.ellipse(ctx, ex + 2, ey - 76, 9, 5, C.rose);

    px.ellipse(ctx, ex, ey + 78, 74, 20, '#2f4c48');
    px.ellipse(ctx, ex, ey + 74, 62, 14, '#3c5c52');

    for (let i = 0; i < 3; i++) {
      const a = 0.3 + 0.5 * Math.max(0, Math.sin(t * 3 - i * 0.9));
      const bx = ex - 12 + i * 16;
      ctx.globalAlpha = a;
      px.line(ctx, bx, ey - 7, bx + 6, ey, C.cream, 2);
      px.line(ctx, bx + 6, ey, bx, ey + 7, C.cream, 2);
      ctx.globalAlpha = 1;
    }

    px.panel(ctx, ex - 58, ey - 100, 116, 32, '#123039', C.orange);
    text(ctx, 'REEF EXIT', ex, ey - 92, { scale: 2, align: 'center', color: C.gold });
    ctx.fillStyle = C.orange;
    ctx.fillRect(ex - 58, ey - 68, 3, 5);
    ctx.fillRect(ex + 55, ey - 68, 3, 5);
  }

  function drawBubbles() {
    for (const b of game.bubbles) {
      const fade = clamp(1 - b.age / b.life, 0, 1);
      ctx.globalAlpha = 0.6 * fade;
      px.ring(ctx, b.x, b.y, b.r, b.r, '#bfe2d6');
      ctx.globalAlpha = 1;
    }
  }

  function drawParticles() {
    for (const p of game.particles) {
      const k = p.life / p.max;
      if (p.kind === 'ring') {
        const r = 4 + (1 - k) * 16;
        ctx.globalAlpha = k * 0.8;
        px.ring(ctx, p.x, p.y, r, r, p.color);
        ctx.globalAlpha = 1;
      } else {
        ctx.globalAlpha = Math.min(1, k + 0.2);
        ctx.fillStyle = p.color;
        ctx.fillRect(Math.round(p.x), Math.round(p.y), p.size, p.size);
        ctx.globalAlpha = 1;
      }
    }
  }

  function drawPopups() {
    for (const p of game.popups) {
      ctx.globalAlpha = Math.min(1, (p.life / p.max) * 1.7);
      text(ctx, p.label, p.x, p.y, { scale: 1, align: 'center', color: C.gold, shadow: '#08141c' });
      ctx.globalAlpha = 1;
    }
  }

  function drawMotes() {
    for (const m of game.motes) {
      const y = ((m.y - game.time * m.v - 6) % VH + VH) % VH;
      const x = m.x + Math.sin(game.time * 0.7 + m.phase) * 4;
      ctx.fillStyle = 'rgba(196,230,219,' + m.a.toFixed(2) + ')';
      ctx.fillRect(Math.round(x), Math.round(y), Math.ceil(m.s), Math.ceil(m.s));
    }
  }

  function renderWorld() {
    const cam = game.cam;
    ctx.fillStyle = waterGrad;
    ctx.fillRect(0, 0, VW, VH);

    drawShafts(cam);
    drawFarLayer(cam);
    drawMidLayer(cam);

    const sh = game.shake;
    const sx = Math.round(-cam.x + Math.sin(game.time * 63) * sh * 4);
    const sy = Math.round(-cam.y + Math.cos(game.time * 51) * sh * 3);

    ctx.save();
    ctx.translate(sx, sy);
    drawFloor();
    drawNearDecor();
    drawPickups();
    drawExitArch();
    drawJellies();
    drawTurtle();
    drawBubbles();
    drawParticles();
    drawPopups();
    ctx.restore();

    drawMotes();
  }

  function drawFrameRect(x, y, w, h, t, color) {
    ctx.fillStyle = color;
    ctx.fillRect(x, y, w, t);
    ctx.fillRect(x, y + h - t, w, t);
    ctx.fillRect(x, y, t, h);
    ctx.fillRect(x + w - t, y, t, h);
  }

  function block(x, y, w, h, r, color) {
    ctx.fillStyle = color;
    ctx.fillRect(x + r, y, w - r * 2, h);
    ctx.fillRect(x, y + r, w, h - r * 2);
  }

  function drawTitleTurtle(cx, cy) {
    const bob = Math.sin(game.time * 1.7) * 1.5;
    const x = Math.round(cx);
    const y = Math.round(cy + bob);
    const orange = C.orange;
    const ember = C.ember;
    const gold = C.gold;
    const cream = C.cream;
    const plate = '#c25c34';

    const baseY = y + 14;
    const rx = 40;
    const ry = 30;

    // tail
    block(x - 50, y + 2, 13, 8, 3, ember);

    // flippers under the shell
    const legs = [[-35, 14], [-18, 17], [8, 17], [24, 14]];
    for (const L of legs) {
      block(x + L[0], baseY + L[1] - 14, 13, 14, 3, ember);
      ctx.fillStyle = plate;
      ctx.fillRect(x + L[0] + 2, baseY + L[1] - 3, 9, 3);
    }

    // carapace: ember rim behind an orange dome
    for (let i = 0; i <= ry + 2; i++) {
      const p = 1 - i / (ry + 2);
      const w = Math.round((rx + 2) * Math.sqrt(Math.max(0, 1 - p * p)));
      ctx.fillStyle = ember;
      ctx.fillRect(x - 4 - w, baseY - ry - 2 + i, w * 2 + 1, 1);
    }
    for (let i = 0; i <= ry; i++) {
      const p = 1 - i / ry;
      const w = Math.round(rx * Math.sqrt(Math.max(0, 1 - p * p)));
      ctx.fillStyle = i < 3 ? gold : orange;
      ctx.fillRect(x - 4 - w, baseY - ry + i, w * 2 + 1, 1);
    }

    // shell plates
    ctx.fillStyle = plate;
    ctx.fillRect(x - 16, y - 10, 2, 20);
    ctx.fillRect(x + 8, y - 12, 2, 22);
    ctx.fillRect(x - 30, y + 2, 22, 2);
    ctx.fillRect(x - 2, y + 2, 26, 2);

    // crown light and cream plastron
    ctx.fillStyle = gold;
    ctx.fillRect(x - 18, y - 9, 24, 2);
    ctx.fillStyle = cream;
    ctx.fillRect(x - 30, y + 13, 58, 3);
    ctx.fillStyle = plate;
    ctx.fillRect(x - 30, y + 16, 58, 2);

    // neck and head
    block(x + 26, y - 8, 20, 16, 5, ember);
    block(x + 27, y - 7, 18, 14, 5, orange);
    block(x + 36, y - 18, 26, 24, 8, ember);
    block(x + 37, y - 17, 24, 22, 7, orange);
    ctx.fillStyle = gold;
    ctx.fillRect(x + 41, y - 14, 13, 3);

    // eye, beak and smile
    ctx.fillStyle = '#221610';
    ctx.fillRect(x + 50, y - 8, 5, 5);
    ctx.fillStyle = cream;
    ctx.fillRect(x + 50, y - 8, 2, 2);
    ctx.fillStyle = cream;
    ctx.fillRect(x + 59, y - 1, 4, 6);
    ctx.fillStyle = ember;
    ctx.fillRect(x + 57, y + 6, 6, 1);

    // bubbles from the beak
    ctx.fillStyle = 'rgba(242,230,200,0.45)';
    ctx.fillRect(x + 65, y - 14, 2, 2);
    ctx.fillRect(x + 69, y - 21, 2, 2);
  }

  function drawTitle() {
    const t = game.time;
    const SX = 20;
    const SY = 20;
    const SW = VW - 40;
    const SH = VH - 40;

    ctx.fillStyle = '#08131c';
    ctx.fillRect(0, 0, VW, VH);

    drawFrameRect(11, 11, VW - 22, VH - 22, 3, C.ember);
    drawFrameRect(14, 14, VW - 28, VH - 28, 4, C.cream);
    drawFrameRect(18, 18, VW - 36, VH - 36, 2, C.orange);

    ctx.fillStyle = '#253a49';
    ctx.fillRect(SX, SY, SW, SH);

    ctx.fillStyle = 'rgba(104,140,158,0.11)';
    for (let y = SY + 2; y < SY + SH; y += 4) ctx.fillRect(SX, y, SW, 1);
    ctx.fillStyle = 'rgba(12,26,36,0.14)';
    for (let y = SY + 4; y < SY + SH; y += 4) ctx.fillRect(SX, y, SW, 1);

    const sheen = ctx.createLinearGradient(SX, SY, SX + SW * 0.75, SY + SH);
    sheen.addColorStop(0, 'rgba(198,232,222,0.10)');
    sheen.addColorStop(0.45, 'rgba(198,232,222,0.02)');
    sheen.addColorStop(1, 'rgba(6,16,22,0.30)');
    ctx.fillStyle = sheen;
    ctx.fillRect(SX, SY, SW, SH);

    for (const b of game.titleBubbles) {
      ctx.globalAlpha = 0.28;
      px.ring(ctx, b.x, b.y, b.r, b.r, '#cfe8de');
      ctx.globalAlpha = 1;
    }

    const bob = Math.sin(t * 1.3) * 1;
    text(ctx, 'TURTLE', VW / 2, 30 + bob, {
      scale: 6,
      spacing: 1,
      align: 'center',
      color: C.cream,
      outline: '#12222d',
      shadow: '#c25a35',
      shadowX: 3,
      shadowY: 4
    });
    text(ctx, 'TACTICS', VW / 2, 76 + bob, {
      scale: 6,
      spacing: 1,
      align: 'center',
      color: C.cream,
      outline: '#12222d',
      shadow: '#c25a35',
      shadowX: 3,
      shadowY: 4
    });

    drawTitleTurtle(VW / 2, 162);

    ctx.globalAlpha = 0.8 + 0.2 * Math.sin(t * 3.4);
    text(ctx, 'PRESS ENTER TO START', VW / 2, 208, {
      scale: 2,
      spacing: 2,
      align: 'center',
      color: C.orange,
      shadow: 'rgba(8,19,28,0.9)',
      shadowX: 1,
      shadowY: 2
    });
    ctx.globalAlpha = 1;

    ctx.fillStyle = 'rgba(6,14,20,0.06)';
    for (let y = SY; y < SY + SH; y += 3) ctx.fillRect(SX, y, SW, 1);
    const v = ctx.createRadialGradient(VW / 2, VH / 2, VH * 0.44, VW / 2, VH / 2, VH * 0.94);
    v.addColorStop(0, 'rgba(3,10,14,0)');
    v.addColorStop(1, 'rgba(3,10,14,0.32)');
    ctx.fillStyle = v;
    ctx.fillRect(SX, SY, SW, SH);
  }

  function drawHud() {
    const band = ctx.createLinearGradient(0, 0, 0, 48);
    band.addColorStop(0, 'rgba(7,17,23,0.58)');
    band.addColorStop(1, 'rgba(7,17,23,0)');
    ctx.fillStyle = band;
    ctx.fillRect(0, 0, VW, 48);

    px.ellipse(ctx, 14, 21, 4, 7, C.limeDeep);
    px.ellipse(ctx, 11, 17, 4, 2, C.lime);
    px.ellipse(ctx, 17, 19, 4, 2, C.lime);

    text(ctx, 'SCORE', 24, 11, { scale: 1, color: '#9dc4bc' });
    text(ctx, String(game.score).padStart(3, '0'), 24, 20, {
      scale: 2,
      color: C.cream,
      shadow: 'rgba(7,17,23,0.9)',
      shadowX: 1,
      shadowY: 1
    });

    for (let i = 0; i < game.maxHearts; i++) {
      const hx = VW - 12 - (game.maxHearts - i) * 18;
      const filled = i < game.hearts;
      if (filled) {
        px.heart(ctx, hx, 13, 2, C.heartDark);
        px.heart(ctx, hx, 12, 2, C.heart);
      } else {
        px.heart(ctx, hx, 12, 2, '#2c4550');
      }
    }

    if (game.flash > 0) {
      ctx.fillStyle = 'rgba(224,96,79,' + (game.flash * 0.24).toFixed(2) + ')';
      ctx.fillRect(0, 0, VW, VH);
    }
  }

  function promptAlpha() {
    return 0.55 + 0.45 * Math.sin(game.time * 4.4);
  }

  function drawGameOver() {
    ctx.fillStyle = 'rgba(7,17,23,0.74)';
    ctx.fillRect(0, 0, VW, VH);

    const w = 304;
    const h = 156;
    const x = (VW - w) / 2;
    const y = 58;
    px.panel(ctx, x, y, w, h, '#16313d', C.orange);
    px.panel(ctx, x + 4, y + 4, w - 8, h - 8, null, 'rgba(242,230,200,0.18)');

    text(ctx, 'OUT OF SHELL', VW / 2, y + 18, { scale: 3, align: 'center', color: C.orange, shadow: '#08141c', shadowX: 2, shadowY: 3 });
    text(ctx, 'THE JELLIES GOT YOU', VW / 2, y + 50, { scale: 1, align: 'center', color: '#9dc4bc' });

    for (let i = 0; i < game.maxHearts; i++) px.heart(ctx, VW / 2 - 23 + i * 18, y + 62, 2, '#2c4550');

    text(ctx, 'SCORE ' + String(game.score).padStart(3, '0'), VW / 2, y + 88, { scale: 2, align: 'center', color: C.cream });

    ctx.globalAlpha = promptAlpha();
    text(ctx, 'PRESS ENTER TO RETRY', VW / 2, y + 118, { scale: 2, align: 'center', color: C.gold, shadow: '#08141c', shadowX: 1, shadowY: 2 });
    ctx.globalAlpha = 1;
  }

  function drawComplete() {
    ctx.fillStyle = 'rgba(7,17,23,0.72)';
    ctx.fillRect(0, 0, VW, VH);

    const w = 334;
    const h = 172;
    const x = (VW - w) / 2;
    const y = 50;
    px.panel(ctx, x, y, w, h, '#16313d', C.orange);
    px.panel(ctx, x + 4, y + 4, w - 8, h - 8, null, 'rgba(242,230,200,0.18)');

    text(ctx, 'REEF REACHED!', VW / 2, y + 18, { scale: 3, align: 'center', color: C.gold, shadow: '#08141c', shadowX: 2, shadowY: 3 });
    text(ctx, 'FINAL SCORE', VW / 2, y + 52, { scale: 1, align: 'center', color: '#9dc4bc' });
    text(ctx, String(game.score).padStart(3, '0'), VW / 2, y + 62, { scale: 3, align: 'center', color: C.cream });

    text(ctx, 'KELP ' + game.eaten + ' / ' + game.totalKelp, VW / 2, y + 92, { scale: 1, align: 'center', color: '#9dc4bc' });

    for (let i = 0; i < game.maxHearts; i++) {
      const hx = VW / 2 - 23 + i * 18;
      if (i < game.hearts) {
        px.heart(ctx, hx, y + 107, 2, C.heartDark);
        px.heart(ctx, hx, y + 106, 2, C.heart);
      } else {
        px.heart(ctx, hx, y + 106, 2, '#2c4550');
      }
    }

    ctx.globalAlpha = promptAlpha();
    text(ctx, 'PRESS ENTER TO REPLAY', VW / 2, y + 132, { scale: 2, align: 'center', color: C.gold, shadow: '#08141c', shadowX: 1, shadowY: 2 });
    ctx.globalAlpha = 1;
  }

  function drawCrt() {
    ctx.fillStyle = 'rgba(6,14,20,0.10)';
    for (let y = 0; y < VH; y += 3) ctx.fillRect(0, y, VW, 1);
    const v = ctx.createRadialGradient(VW / 2, VH / 2, VH * 0.38, VW / 2, VH / 2, VH * 0.98);
    v.addColorStop(0, 'rgba(3,10,14,0)');
    v.addColorStop(1, 'rgba(3,10,14,0.52)');
    ctx.fillStyle = v;
    ctx.fillRect(0, 0, VW, VH);
  }

  function render() {
    if (game.state === 'title') {
      drawTitle();
      return;
    }
    renderWorld();
    drawCrt();
    drawHud();
    if (game.state === 'gameover') drawGameOver();
    if (game.state === 'complete') drawComplete();
  }

  let last = performance.now();

  function loop(now) {
    let dt = (now - last) / 1000;
    last = now;
    if (!isFinite(dt) || dt < 0) dt = 0;
    if (dt > 0.08) dt = 0.08;
    update(dt, readInput());
    render();
    requestAnimationFrame(loop);
  }

  syncMuteButton();
  beginRun();
  game.state = 'title';
  requestAnimationFrame(loop);
})();
