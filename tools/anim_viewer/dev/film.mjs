// For working on animations: films one frame by frame and records its sound. Not
// part of the viewer. With the page open and in front (browsers slow down hidden
// tabs), run this in the browser console:
//
//   await import('/dev/film.mjs')
//   await film('normal', 284, 0, 'player', false)    label, move, turn, side, fast?
//   await film('fast', 284, 0, 'player', true)
//   await film('door', 'maps/doors-and-stairs-enter-a-house')    anything else, by its key in public/scenes.json
//   sheets(['normal', 'fast'], { step: 8 })          contact sheets, one picture per 8 frames
//   still('normal')                                  stretches where the picture doesn't change
//   timeline('normal')                               running effects and sounds per frame
//   restored('fast')                                 does it leave the screen as it was?
//   leftovers('fast')                                sprites and tasks it forgot to clean up
//   graph(['normal', 'fast'])                        loudness, with the animation's end in red
//   await sweep()                                    plays all fast versions from both sides (two
//                                                    minutes) and lists those that leave the
//                                                    screen, sprites or tasks different
//
// film() plays at normal speed and records the sound too, without sending it to the
// speakers; click on the page once first, or the browser keeps the sound off. A sixth
// argument slows it down (2 = half speed) to catch every single frame, without sound.
//
// Reload the page afterwards to get the normal viewer back.

const FPS = 16777216 / 280896;
const SOUND_LAG = 15; // frames the sound comes out after the picture
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const nextPaint = () => new Promise((r) => requestAnimationFrame(r));

export function findViewer() {
  const root = document.getElementById('root');
  const stack = [root[Object.keys(root).find((k) => k.startsWith('__reactContainer$'))]];
  while (stack.length) {
    const fiber = stack.pop();
    if (!fiber) continue;
    for (let hook = fiber.memoizedState; hook && typeof hook === 'object'; hook = hook.next)
      if (hook.memoizedState?.romHash) return hook.memoizedState;
    stack.push(fiber.sibling, fiber.child);
  }
}

const films = {};
let originalProcess;

async function ready() {
  const start = performance.now();
  while (!findViewer() && performance.now() - start < 25000) await sleep(50);
  return !!findViewer();
}

async function film(label, move, turn = 0, side = 'player', fast = false, slow = 1) {
  const viewer = findViewer();
  const emulator = viewer.emulator;
  const screen = document.querySelector('canvas');
  const node = emulator.SDL2.audio.scriptProcessorNode;
  const context = emulator.SDL2.audioContext;
  if (context.state !== 'running') await Promise.race([context.resume(), sleep(500)]);
  viewer.cancel();
  const scene = typeof move === 'string' ? (await (await fetch('/scenes.json')).json()).scenes.find((s) => s.key === move).scene : 0;
  const start = await viewer.prepare(scene ? { scene } : { move, turn }, side);

  const frames = [];
  const trace = [];
  const chunks = [];
  let recording = false;
  let soundStart = 0;
  let samples = 0;
  let current = null;
  let begin = null;
  let end = null;
  originalProcess ??= node.onaudioprocess;
  node.onaudioprocess = (event) => {
    originalProcess.call(node, event);
    const [left, right] = [0, 1].map((i) => event.outputBuffer.getChannelData(i));
    if (recording) {
      chunks.push(left.map((value, i) => (value + right[i]) / 2));
      samples += left.length;
    }
    left.fill(0);
    right.fill(0);
  };
  emulator.setLogger(({ message }) => {
    const [prefix, tag, ...hex] = message.trim().split(' ');
    if (prefix !== 'AV') return;
    const values = hex.map((h) => parseInt(h, 16));
    viewer.hear(tag, values);
    if (tag === 'START') {
      soundStart = samples;
      begin = values;
    }
    if (tag === 'FRAME') {
      trace.push(values);
      current = values[0];
    }
    if (tag === 'END') end = values;
  });

  const picture = () => {
    const copy = document.createElement('canvas');
    copy.width = 240;
    copy.height = 160;
    copy.getContext('2d', { willReadFrequently: true }).drawImage(screen, 0, 0, 240, 160);
    return copy;
  };
  viewer.setMuted(false);
  emulator.setFastForwardMultiplier(slow > 1 ? -slow : 1);
  viewer.load(start);
  await sleep(200);
  await nextPaint();
  const rest = picture();
  const state = start.slice();
  const request = new DataView(state.buffer, viewer.requestOffset);
  request.setUint16(4, viewer.nextId++, true);
  if (!scene) request.setUint16(6, move, true);
  request.setUint8(8, side === 'opponent' ? 1 : 0);
  request.setUint8(9, turn);
  request.setUint16(10, (fast ? 1 : 0) | 2 | 4, true); // game speed, no music, trace
  emulator.pauseGame();
  emulator.FS.writeFile('/data/states/anim_viewer.ss1', state);
  emulator.loadStateSlot(1, 0);
  recording = true;
  emulator.resumeGame();
  const begun = performance.now();
  while (!end && performance.now() - begun < 60000) {
    await nextPaint();
    if (current !== null) frames.push([current, picture()]);
    current = null;
  }
  await sleep(400); // the sound that is still on its way out
  node.onaudioprocess = originalProcess;
  viewer.setMuted(true);
  emulator.setFastForwardMultiplier(1);

  const pcm = new Float32Array(samples);
  chunks.reduce((at, chunk) => (pcm.set(chunk, at), at + chunk.length), 0);
  const hash = ([n, copy]) => {
    const pixels = new Uint32Array(copy.getContext('2d').getImageData(0, 0, 240, 112).data.buffer);
    return [n, pixels.reduce((h, p) => (Math.imul(h, 31) + p) | 0, 0)];
  };
  films[label] = { frames, trace, hashes: frames.map(hash), rest: hash([0, rest])[1], pcm, soundStart, rate: context.sampleRate, visual: end?.[2], total: end?.[3], leftovers: end && [end[4] - begin[4], end[5] - begin[5]] };
  return { label, visual: end?.[2], total: end?.[3], captured: frames.length };
}

function overlay(width, height) {
  document.querySelectorAll('.dev-overlay').forEach((e) => e.remove());
  const canvas = document.createElement('canvas');
  canvas.className = 'dev-overlay';
  Object.assign(canvas, { width, height });
  canvas.style.cssText = 'position:fixed;top:0;left:0;width:100%;z-index:99;background:#fff';
  document.body.append(canvas);
  return canvas.getContext('2d');
}

function sheets(labels, { from = 0, to = 9999, step = 8, cols = 8 } = {}) {
  const picks = labels.map((label) => {
    let next = from;
    return films[label].frames.filter(([n]) => {
      if (n < next || n > to) return false;
      next = n - ((n - from) % step) + step;
      return true;
    });
  });
  const rows = picks.map((pick) => Math.ceil(pick.length / cols));
  const g = overlay(cols * 242, rows.reduce((sum, r) => sum + r * 114 + 26, 0));
  let y = 0;
  labels.forEach((label, i) => {
    g.fillStyle = '#000';
    g.font = 'bold 22px sans-serif';
    g.fillText(`${label}: ${films[label].visual} / ${films[label].total} frames`, 4, y + 20);
    y += 26;
    picks[i].forEach(([n, picture], k) => {
      const [px, py] = [(k % cols) * 242, y + Math.floor(k / cols) * 114];
      g.drawImage(picture, 0, 0, 240, 112, px, py, 240, 112);
      g.fillStyle = '#fff';
      g.fillRect(px, py, 48, 22);
      g.fillStyle = '#d00';
      g.fillText(n, px + 2, py + 19);
    });
    y += rows[i] * 114;
  });
}

function still(label, min = 5) {
  const runs = [];
  const { hashes } = films[label];
  let start = null;
  hashes.forEach(([n, hash], i) => {
    if (i && hash === hashes[i - 1][1]) start ??= hashes[i - 1][0];
    else if (start !== null) {
      if (hashes[i - 1][0] - start >= min) runs.push([start, hashes[i - 1][0]]);
      start = null;
    }
  });
  if (start !== null) runs.push([start, hashes.at(-1)[0]]);
  return runs;
}

const restored = (label) => films[label].rest === films[label].hashes.at(-1)[1];

const leftovers = (label) => films[label].leftovers;

// "from-to:effects,sound tasks,sound playing,script position,background fade"
function timeline(label) {
  const runs = [];
  const base = films[label].trace[0][4];
  for (const [n, effects, sounds, playing, script, fade] of films[label].trace) {
    const key = [effects, sounds, playing, script - base, fade].join();
    if (runs.at(-1)?.key === key) runs.at(-1).to = n;
    else runs.push({ key, from: n, to: n });
  }
  return runs.map((run) => `${run.from}-${run.to}:${run.key}`).join(' | ');
}

// Loudness per frame of the animation. Index 0 is its first frame.
function loudness(label) {
  const { pcm, soundStart, rate } = films[label];
  const size = rate / FPS;
  const levels = [];
  for (let at = soundStart + SOUND_LAG * size; at + size < pcm.length; at += size) {
    const part = pcm.subarray(Math.floor(at), Math.floor(at + size));
    const mean = part.reduce((a, b) => a + b, 0) / part.length;
    levels.push(Math.round(1000 * Math.sqrt(part.reduce((a, b) => a + (b - mean) ** 2, 0) / part.length)));
  }
  return levels;
}

function graph(labels) {
  const row = 74;
  const longest = Math.max(...labels.map((label) => films[label].total)) + 40;
  const scale = 1100 / longest;
  const g = overlay(1100, row * labels.length);
  g.font = '14px sans-serif';
  labels.forEach((label, i) => {
    const y = (i + 1) * row - 4;
    const { visual, total } = films[label];
    g.fillStyle = '#446';
    loudness(label).forEach((level, n) => g.fillRect(n * scale, y - level * 0.3, Math.ceil(scale), level * 0.3));
    g.fillStyle = '#080';
    g.fillRect(visual * scale, y - 34, 1, 34);
    g.fillStyle = '#d00';
    g.fillRect(total * scale, y - 60, 1, 60);
    g.fillText(`${label} ${total}`, Math.min(total * scale + 4, 960), y - 46);
    g.fillStyle = '#999';
    g.fillRect(0, y, 1100, 1);
  });
}

// Moves that hide or change the Pokémon on purpose (Dig, Dive, Teleport, Transform) are
// listed too, so each one comes with whether its normal version leaves the same screen.
async function sweep() {
  const viewer = findViewer();
  const screen = document.querySelector('canvas');
  const copy = document.createElement('canvas').getContext('2d', { willReadFrequently: true });
  // The canvas can only be read right after it's painted.
  const picture = async (paints) => {
    for (let i = 0; i < paints; i++) await nextPaint();
    copy.drawImage(screen, 0, 0, 240, 160);
    return copy.getImageData(0, 0, 240, 112).data.join();
  };
  let begin;
  let left;
  const battle = await viewer.prepare({ move: 1, turn: 0 });
  viewer.setTurbo(true);
  viewer.emulator.setLogger(({ message }) => {
    const [prefix, tag, ...hex] = message.trim().split(' ');
    if (prefix !== 'AV') return;
    const values = hex.map((h) => parseInt(h, 16));
    viewer.hear(tag, values);
    if (tag === 'START') begin = values;
    if (tag === 'END') left = [values[4] - begin[4], values[5] - begin[5]];
  });
  const play = async ({ move, turn }, attacker, speed) => {
    await viewer.play({ target: { move, turn }, attacker, speed, music: false });
    return picture(4);
  };
  viewer.load(battle);
  await sleep(200);
  const before = await picture(4);
  const found = [];
  for (const entry of (await (await fetch('/moves.json')).json()).filter((m) => m.fast))
    for (const attacker of ['player', 'opponent']) {
      const label = `${entry.name} ${entry.turn} ${attacker}`;
      try {
        const after = await play(entry, attacker, 'fast');
        if (left[0] || left[1]) found.push(`${label}: ${left} sprites and tasks left`);
        if (after !== before) found.push(`${label}: screen differs, normal version ${after === (await play(entry, attacker, 'normal')) ? 'leaves the same' : 'does NOT'}`);
      } catch (error) {
        found.push(`${label}: ${error.message}`);
      }
    }
  return found;
}

Object.assign(window, { ready, film, films, sheets, still, restored, leftovers, timeline, loudness, graph, sweep });
