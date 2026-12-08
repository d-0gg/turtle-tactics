/* Turtle Tactics - tiny WebAudio synth for bright arcade plucks and bells. */
(function () {
  const TT = (window.TT = window.TT || {});

  const audio = {
    ctx: null,
    bus: null,
    echo: null,
    muted: false,
    ready: false,

    init() {
      if (this.ctx) {
        if (this.ctx.state === 'suspended') this.ctx.resume();
        return;
      }
      const AC = window.AudioContext || window.webkitAudioContext;
      if (!AC) return;
      const ctx = new AC();
      this.ctx = ctx;

      const master = ctx.createGain();
      master.gain.value = this.muted ? 0 : 0.55;

      const warmth = ctx.createBiquadFilter();
      warmth.type = 'lowpass';
      warmth.frequency.value = 7800;
      warmth.Q.value = 0.4;

      master.connect(warmth);
      warmth.connect(ctx.destination);
      this.bus = warmth;

      const delay = ctx.createDelay(0.5);
      delay.delayTime.value = 0.115;
      const feedback = ctx.createGain();
      feedback.gain.value = 0.32;
      const wet = ctx.createGain();
      wet.gain.value = 0.18;
      delay.connect(feedback);
      feedback.connect(delay);
      delay.connect(wet);
      wet.connect(this.bus);
      this.echo = delay;

      this.master = master;
      this.ready = true;
    },

    setMuted(muted) {
      this.muted = !!muted;
      if (!this.ctx) return;
      this.master.gain.setTargetAtTime(this.muted ? 0 : 0.55, this.ctx.currentTime, 0.02);
    },

    toggle() {
      this.setMuted(!this.muted);
      return this.muted;
    },

    note(freq, opts) {
      if (!this.ready) return;
      opts = opts || {};
      const ctx = this.ctx;
      const t0 = ctx.currentTime + (opts.delay || 0);
      const dur = opts.dur == null ? 0.24 : opts.dur;
      const peak = opts.gain == null ? 0.2 : opts.gain;

      const osc = ctx.createOscillator();
      osc.type = opts.type || 'triangle';
      osc.frequency.setValueAtTime(freq, t0);
      if (opts.glide) osc.frequency.exponentialRampToValueAtTime(Math.max(20, opts.glide), t0 + dur * 0.85);

      const env = ctx.createGain();
      env.gain.setValueAtTime(0.0001, t0);
      env.gain.exponentialRampToValueAtTime(peak, t0 + 0.006);
      env.gain.exponentialRampToValueAtTime(0.0001, t0 + dur);

      osc.connect(env);
      env.connect(this.bus);
      if (opts.wet) {
        const send = ctx.createGain();
        send.gain.value = opts.wet;
        env.connect(send);
        send.connect(this.echo);
      }
      osc.start(t0);
      osc.stop(t0 + dur + 0.06);
    },

    noise(dur, opts) {
      if (!this.ready) return;
      opts = opts || {};
      const ctx = this.ctx;
      const t0 = ctx.currentTime + (opts.delay || 0);
      const len = Math.floor(ctx.sampleRate * dur);
      if (len <= 0) return;
      const buffer = ctx.createBuffer(1, len, ctx.sampleRate);
      const data = buffer.getChannelData(0);
      for (let i = 0; i < len; i++) data[i] = (Math.random() * 2 - 1) * (1 - i / len);

      const src = ctx.createBufferSource();
      src.buffer = buffer;
      const filter = ctx.createBiquadFilter();
      filter.type = 'bandpass';
      filter.frequency.value = opts.freq || 950;
      filter.Q.value = 0.7;
      const env = ctx.createGain();
      env.gain.value = opts.gain == null ? 0.08 : opts.gain;
      src.connect(filter);
      filter.connect(env);
      env.connect(this.bus);
      src.start(t0);
    },

    bubble(offset) {
      this.note(880, { type: 'sine', dur: 0.12, gain: 0.05, glide: 300, delay: offset || 0, wet: 0.15 });
    },

    bite(streak) {
      if (!this.ready) return;
      const pentatonic = [0, 2, 4, 7, 9, 12, 14, 16];
      const step = pentatonic[Math.min(Math.max(streak, 0), pentatonic.length - 1)];
      const freq = 587.33 * Math.pow(2, step / 12);
      this.note(freq, { type: 'triangle', dur: 0.24, gain: 0.19, wet: 0.4 });
      this.note(freq * 2, { type: 'sine', dur: 0.16, gain: 0.07, wet: 0.3 });
      this.bubble(0.03);
    },

    hit() {
      this.note(170, { type: 'sawtooth', dur: 0.34, gain: 0.2, glide: 70, wet: 0.1 });
      this.note(320, { type: 'square', dur: 0.16, gain: 0.07, glide: 120 });
      this.noise(0.26, { gain: 0.11, freq: 620 });
    },

    start() {
      this.note(523.25, { type: 'triangle', dur: 0.15, gain: 0.17, wet: 0.3 });
      this.note(783.99, { type: 'triangle', dur: 0.32, gain: 0.16, delay: 0.1, wet: 0.45 });
    },

    replay() {
      this.note(659.25, { type: 'triangle', dur: 0.14, gain: 0.15, wet: 0.3 });
      this.note(987.77, { type: 'triangle', dur: 0.3, gain: 0.14, delay: 0.09, wet: 0.45 });
    },

    finish() {
      const steps = [0, 4, 7, 12, 16, 19, 24, 28];
      steps.forEach((semi, i) => {
        const freq = 523.25 * Math.pow(2, semi / 12);
        this.note(freq, { type: 'triangle', dur: 0.9, gain: 0.15, delay: i * 0.085, wet: 0.5 });
        this.note(freq * 2, { type: 'sine', dur: 0.5, gain: 0.045, delay: i * 0.085, wet: 0.35 });
      });
      this.noise(0.7, { gain: 0.045, freq: 2400, delay: 0.1 });
    },

    gameOver() {
      const steps = [0, -3, -7, -12];
      steps.forEach((semi, i) => {
        this.note(392 * Math.pow(2, semi / 12), {
          type: 'triangle',
          dur: 0.42,
          gain: 0.14,
          delay: i * 0.15,
          wet: 0.25
        });
      });
    },

    click() {
      this.note(1046.5, { type: 'square', dur: 0.06, gain: 0.05 });
    }
  };

  TT.audio = audio;
})();
