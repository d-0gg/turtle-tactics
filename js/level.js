/* Turtle Tactics - single level layout: kelp, jellies, scenery, reef exit. */
(function () {
  const TT = (window.TT = window.TT || {});

  function makeRng(seed) {
    let s = seed >>> 0;
    return function () {
      s = (s * 1664525 + 1013904223) >>> 0;
      return s / 4294967296;
    };
  }

  TT.createLevel = function () {
    const width = 2520;
    const height = 440;
    const rand = makeRng(0x7a17c3);

    // Bright fronds down the main route, with an empty teaching stretch up front.
    const mainKelp = [
      [148, 252], [214, 206], [286, 268], [356, 232], [432, 200], [512, 258],
      [596, 222], [668, 270], [748, 212], [826, 256], [906, 226], [986, 272],
      [1064, 214], [1146, 264], [1230, 230], [1312, 272], [1396, 206], [1478, 258],
      [1562, 232], [1648, 272], [1732, 210], [1820, 262], [1904, 228], [1992, 268],
      [2082, 212], [2170, 258], [2252, 230]
    ];

    // Side pockets: swim up or down away from the route for a bonus cluster.
    const pockets = [
      { x: 506, y: 104, kelp: [[466, 136], [506, 100], [546, 136]] },
      { x: 1130, y: 380, kelp: [[1090, 350], [1130, 382], [1170, 350]] },
      { x: 1600, y: 96, kelp: [[1560, 128], [1600, 92], [1640, 128]] }
    ];

    const kelp = [];
    mainKelp.forEach((entry, i) => {
      kelp.push({ x: entry[0], y: entry[1], phase: i * 1.37 + 0.4, size: 1 + (i % 4) * 0.07, alive: true });
    });
    pockets.forEach((pk, pi) => {
      pk.kelp.forEach((entry, ki) => {
        kelp.push({ x: entry[0], y: entry[1], phase: pi * 2.1 + ki * 1.6, size: 0.98 + ki * 0.06, alive: true });
      });
    });

    // Slow jellies, introduced well after the open practice water.
    const jellies = [
      { baseX: 812, baseY: 236, bob: 30, period: 4.2, drift: 10, phase: 0.4, size: 1.0 },
      { baseX: 918, baseY: 158, bob: 22, period: 5.1, drift: 12, phase: 1.7, size: 0.9 },
      { baseX: 1016, baseY: 300, bob: 18, period: 4.6, drift: 9, phase: 3.1, size: 1.0 },
      { baseX: 1150, baseY: 196, bob: 34, period: 5.6, drift: 14, phase: 0.9, size: 1.1 },
      { baseX: 1288, baseY: 286, bob: 24, period: 4.0, drift: 10, phase: 2.4, size: 0.95 },
      { baseX: 1420, baseY: 186, bob: 30, period: 5.3, drift: 12, phase: 4.2, size: 1.0 },
      { baseX: 1548, baseY: 300, bob: 22, period: 4.4, drift: 11, phase: 1.2, size: 0.9 },
      { baseX: 1704, baseY: 214, bob: 34, period: 5.9, drift: 13, phase: 3.6, size: 1.05 },
      { baseX: 1860, baseY: 288, bob: 26, period: 4.8, drift: 10, phase: 0.2, size: 1.0 },
      { baseX: 2004, baseY: 196, bob: 30, period: 5.5, drift: 12, phase: 2.9, size: 1.0 }
    ].map((j) => ({ ...j, x: j.baseX, y: j.baseY }));

    const far = [];
    const farSpan = width * 0.35 + 540;
    for (let x = 0; x < farSpan; x += 26 + rand() * 22) {
      far.push({ x, y: 300 + rand() * 190, h: 110 + rand() * 170, phase: rand() * 9 });
    }

    const mid = [];
    const midSpan = width * 0.62 + 540;
    for (let x = 0; x < midSpan; x += 30 + rand() * 26) {
      mid.push({ x, y: 320 + rand() * 170, h: 80 + rand() * 140, phase: rand() * 9 });
    }

    const near = [];
    for (let i = 0; i < 72; i++) {
      const x = 20 + rand() * (width - 60);
      if (kelp.some((k) => Math.abs(k.x - x) < 28)) continue;
      near.push({ x, y: 392 + rand() * 36, h: 70 + rand() * 120, phase: rand() * 9, tone: rand() });
    }

    const floor = [];
    for (let x = -30; x < width + 60; x += 44 + rand() * 46) {
      floor.push({ x, y: 404 + rand() * 22, rx: 24 + rand() * 34, ry: 10 + rand() * 13, tone: rand() });
    }

    const shafts = [];
    for (let i = 0; i < 12; i++) {
      shafts.push({ x: 30 + i * 190 + rand() * 50, w: 26 + rand() * 30, lean: 26 + rand() * 26 });
    }

    const ledges = [
      { x: 506, y: 54, rx: 88, ry: 26 },
      { x: 1130, y: 424, rx: 92, ry: 26 },
      { x: 1600, y: 46, rx: 88, ry: 26 }
    ];

    const vents = [
      { x: 506, y: 150, rate: 2.4 },
      { x: 1130, y: 400, rate: 2.0 },
      { x: 1600, y: 150, rate: 2.4 },
      { x: 300, y: 402, rate: 0.8 },
      { x: 760, y: 404, rate: 0.7 },
      { x: 1350, y: 402, rate: 0.7 },
      { x: 1980, y: 404, rate: 0.8 }
    ];

    return {
      width,
      height,
      kelp,
      jellies,
      pockets,
      farKelp: far,
      midKelp: mid,
      nearKelp: near,
      floor,
      shafts,
      ledges,
      vents,
      exit: { x: 2400, y: 300, triggerX: 2384 }
    };
  };
})();
