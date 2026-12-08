/* Turtle Tactics - pixel palette, bitmap font and hard-edged drawing helpers. */
(function () {
  const TT = (window.TT = window.TT || {});

  TT.C = {
    ink: '#0a141c',
    deep: '#122430',
    navy: '#1b3241',
    steel: '#2b4e60',
    slate: '#3f6d7c',
    sea: '#5e98a1',
    foam: '#8ec4b6',
    mist: '#aed8c9',
    cream: '#f2e6c8',
    sand: '#d6c49e',
    orange: '#e07040',
    ember: '#b8492a',
    gold: '#f0a54a',
    lime: '#cdea6d',
    limeDeep: '#8dbb48',
    limePale: '#e9f8a8',
    olive: '#5c7a58',
    moss: '#415e4f',
    kelpDark: '#2c4a45',
    rose: '#c9728e',
    rosePale: '#eab2c2',
    roseDeep: '#8f4a64',
    shell: '#4d8b68',
    shellDark: '#2f5f4a',
    carapace: '#8a7b4d',
    carapaceLight: '#b3a06a',
    carapaceDark: '#5c5232',
    skin: '#7cc09d',
    skinDark: '#4c8d76',
    heart: '#e0604f',
    heartDark: '#8d3128'
  };

  const rows = (s) => s.split('|');

  const FONT = {
    ' ': rows('00000|00000|00000|00000|00000|00000|00000'),
    A: rows('01110|10001|10001|11111|10001|10001|10001'),
    B: rows('11110|10001|10001|11110|10001|10001|11110'),
    C: rows('01110|10001|10000|10000|10000|10001|01110'),
    D: rows('11110|10001|10001|10001|10001|10001|11110'),
    E: rows('11111|10000|10000|11110|10000|10000|11111'),
    F: rows('11111|10000|10000|11110|10000|10000|10000'),
    G: rows('01110|10001|10000|10111|10001|10001|01110'),
    H: rows('10001|10001|10001|11111|10001|10001|10001'),
    I: rows('11111|00100|00100|00100|00100|00100|11111'),
    J: rows('00111|00010|00010|00010|00010|10010|01100'),
    K: rows('10001|10010|10100|11000|10100|10010|10001'),
    L: rows('10000|10000|10000|10000|10000|10000|11111'),
    M: rows('10001|11011|10101|10101|10001|10001|10001'),
    N: rows('10001|11001|10101|10011|10001|10001|10001'),
    O: rows('01110|10001|10001|10001|10001|10001|01110'),
    P: rows('11110|10001|10001|11110|10000|10000|10000'),
    Q: rows('01110|10001|10001|10001|10101|10010|01101'),
    R: rows('11110|10001|10001|11110|10100|10010|10001'),
    S: rows('01111|10000|10000|01110|00001|00001|11110'),
    T: rows('11111|00100|00100|00100|00100|00100|00100'),
    U: rows('10001|10001|10001|10001|10001|10001|01110'),
    V: rows('10001|10001|10001|10001|10001|01010|00100'),
    W: rows('10001|10001|10001|10101|10101|11011|10001'),
    X: rows('10001|10001|01010|00100|01010|10001|10001'),
    Y: rows('10001|10001|01010|00100|00100|00100|00100'),
    Z: rows('11111|00001|00010|00100|01000|10000|11111'),
    0: rows('01110|10001|10011|10101|11001|10001|01110'),
    1: rows('00100|01100|00100|00100|00100|00100|01110'),
    2: rows('01110|10001|00001|00010|00100|01000|11111'),
    3: rows('11111|00010|00100|00010|00001|10001|01110'),
    4: rows('00010|00110|01010|10010|11111|00010|00010'),
    5: rows('11111|10000|11110|00001|00001|10001|01110'),
    6: rows('00110|01000|10000|11110|10001|10001|01110'),
    7: rows('11111|00001|00010|00100|01000|01000|01000'),
    8: rows('01110|10001|10001|01110|10001|10001|01110'),
    9: rows('01110|10001|10001|01111|00001|00010|01100'),
    '.': rows('00000|00000|00000|00000|00000|00000|00100'),
    ',': rows('00000|00000|00000|00000|00000|00100|01000'),
    ':': rows('00000|00100|00000|00000|00100|00000|00000'),
    '!': rows('00100|00100|00100|00100|00100|00000|00100'),
    '?': rows('01110|10001|00001|00010|00100|00000|00100'),
    '-': rows('00000|00000|00000|11111|00000|00000|00000'),
    '/': rows('00001|00010|00010|00100|01000|01000|10000'),
    "'": rows('00100|00100|00000|00000|00000|00000|00000'),
    '+': rows('00000|00100|00100|11111|00100|00100|00000'),
    '>': rows('01000|00100|00010|00001|00010|00100|01000'),
    '<': rows('00010|00100|01000|10000|01000|00100|00010'),
    '(': rows('00010|00100|01000|01000|01000|00100|00010'),
    ')': rows('00010|00100|00010|00010|00010|00100|00010')
  };

  function textWidth(str, scale, spacing) {
    const s = String(str);
    if (!s.length) return 0;
    scale = scale || 1;
    spacing = spacing == null ? 1 : spacing;
    return s.length * (5 + spacing) * scale - spacing * scale;
  }

  function paint(ctx, str, x, y, color, scale, spacing) {
    ctx.fillStyle = color;
    let cx = x;
    for (let i = 0; i < str.length; i++) {
      const glyph = FONT[str[i]] || FONT['?'];
      for (let r = 0; r < 7; r++) {
        const row = glyph[r] || '00000';
        let run = -1;
        for (let c = 0; c <= 5; c++) {
          const on = c < 5 && row[c] === '1';
          if (on && run < 0) run = c;
          else if (!on && run >= 0) {
            ctx.fillRect(cx + run * scale, y + r * scale, (c - run) * scale, scale);
            run = -1;
          }
        }
      }
      cx += (5 + spacing) * scale;
    }
  }

  function drawText(ctx, str, x, y, opts) {
    opts = opts || {};
    const scale = opts.scale || 1;
    const spacing = opts.spacing == null ? 1 : opts.spacing;
    const s = String(str).toUpperCase();
    const width = textWidth(s, scale, spacing);
    let sx = x;
    if (opts.align === 'center') sx = x - width / 2;
    else if (opts.align === 'right') sx = x - width;
    sx = Math.round(sx);
    const sy = Math.round(y);

    if (opts.shadow) {
      paint(ctx, s, sx + (opts.shadowX == null ? 2 : opts.shadowX), sy + (opts.shadowY == null ? 2 : opts.shadowY), opts.shadow, scale, spacing);
    }
    if (opts.outline) {
      const ring = [[-1, 0], [1, 0], [0, -1], [0, 1], [-1, -1], [1, -1], [-1, 1], [1, 1]];
      for (let i = 0; i < ring.length; i++) paint(ctx, s, sx + ring[i][0], sy + ring[i][1], opts.outline, scale, spacing);
    }
    paint(ctx, s, sx, sy, opts.color || TT.C.cream, scale, spacing);
    return width;
  }

  function ellipse(ctx, cx, cy, rx, ry, color) {
    ctx.fillStyle = color;
    const c = Math.round(cx);
    const r = Math.round(cy);
    const ax = Math.max(0.5, rx);
    const ay = Math.max(0.5, ry);
    for (let y = -Math.ceil(ay); y <= Math.ceil(ay); y++) {
      const t = 1 - (y * y) / (ay * ay);
      if (t <= 0) continue;
      const w = Math.round(ax * Math.sqrt(t));
      if (w <= 0) continue;
      ctx.fillRect(c - w, r + y, w * 2 + 1, 1);
    }
  }

  function ring(ctx, cx, cy, rx, ry, color) {
    ctx.fillStyle = color;
    const c = Math.round(cx);
    const r = Math.round(cy);
    for (let y = -Math.ceil(ry); y <= Math.ceil(ry); y++) {
      const t = 1 - (y * y) / (ry * ry);
      if (t <= 0) continue;
      const w = Math.round(rx * Math.sqrt(t));
      if (w <= 0) continue;
      ctx.fillRect(c - w, r + y, 1, 1);
      ctx.fillRect(c + w, r + y, 1, 1);
    }
  }

  function line(ctx, x0, y0, x1, y1, color, thick) {
    ctx.fillStyle = color;
    thick = thick || 1;
    const dx = x1 - x0;
    const dy = y1 - y0;
    const steps = Math.max(1, Math.round(Math.max(Math.abs(dx), Math.abs(dy))));
    const off = Math.floor(thick / 2);
    for (let i = 0; i <= steps; i++) {
      const x = Math.round(x0 + (dx * i) / steps);
      const y = Math.round(y0 + (dy * i) / steps);
      ctx.fillRect(x - off, y - off, thick, thick);
    }
  }

  function panel(ctx, x, y, w, h, fill, border) {
    x = Math.round(x);
    y = Math.round(y);
    w = Math.round(w);
    h = Math.round(h);
    if (fill) {
      ctx.fillStyle = fill;
      ctx.fillRect(x + 2, y + 1, w - 4, h - 2);
      ctx.fillRect(x + 1, y + 2, w - 2, h - 4);
      ctx.fillRect(x, y + 3, w, h - 6);
    }
    if (border) {
      ctx.fillStyle = border;
      ctx.fillRect(x + 3, y, w - 6, 1);
      ctx.fillRect(x + 3, y + h - 1, w - 6, 1);
      ctx.fillRect(x, y + 3, 1, h - 6);
      ctx.fillRect(x + w - 1, y + 3, 1, h - 6);
      ctx.fillRect(x + 2, y + 1, 1, 1);
      ctx.fillRect(x + w - 3, y + 1, 1, 1);
      ctx.fillRect(x + 2, y + h - 2, 1, 1);
      ctx.fillRect(x + w - 3, y + h - 2, 1, 1);
      ctx.fillRect(x + 1, y + 2, 1, 1);
      ctx.fillRect(x + w - 2, y + 2, 1, 1);
      ctx.fillRect(x + 1, y + h - 3, 1, 1);
      ctx.fillRect(x + w - 2, y + h - 3, 1, 1);
    }
  }

  const HEART = ['0110110', '1111111', '1111111', '0111110', '0011100', '0001000'];

  function heart(ctx, x, y, scale, color) {
    ctx.fillStyle = color;
    for (let r = 0; r < HEART.length; r++) {
      const row = HEART[r];
      let run = -1;
      for (let c = 0; c <= 7; c++) {
        const on = c < 7 && row[c] === '1';
        if (on && run < 0) run = c;
        else if (!on && run >= 0) {
          ctx.fillRect(x + run * scale, y + r * scale, (c - run) * scale, scale);
          run = -1;
        }
      }
    }
  }

  TT.px = {
    drawText: drawText,
    textWidth: textWidth,
    ellipse: ellipse,
    ring: ring,
    line: line,
    panel: panel,
    heart: heart
  };
  TT.text = drawText;
})();
