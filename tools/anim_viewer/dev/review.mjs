// For checking scenes.py: plays many scenes quickly and shows a row of pictures of each,
// with its number and duration. Open http://localhost:5178/?capture,
// keep it in front, and run in the console:
//
//   await import('/dev/review.mjs')
//   await review(1, 20)              scenes 1 to 20, as numbered in public/scenes.json
//   await review([5, 9], { speed: 2 })
//   await review([5, 9], { gameSpeed: 'normal' })    without the shorter versions
//
// Reload the page afterwards to get the viewer back.

import { findViewer } from './film.mjs';

const nextPaint = () => new Promise((r) => requestAnimationFrame(r));

async function review(from, to, { speed = 6, cols = 9, side = 'player', loopFrames = 240, limit = 3600, gameSpeed = 'fast' } = {}) {
  const { scenes } = await (await fetch('/scenes.json')).json();
  const picked = Array.isArray(from) ? scenes.filter((s) => from.includes(s.scene)) : scenes.filter((s) => s.scene >= from && s.scene <= to);
  if (Array.isArray(from) && typeof to === 'object') ({ speed = 6, cols = 9, side = 'player', loopFrames = 240, limit = 3600, gameSpeed = 'fast' } = to);
  const viewer = findViewer();
  const screen = document.querySelector('canvas:not(.dev-overlay)');
  document.querySelectorAll('.dev-overlay').forEach((e) => e.remove());
  const [w, h] = [150, 100];
  const sheet = Object.assign(document.createElement('canvas'), { className: 'dev-overlay', width: cols * (w + 2), height: picked.length * (h + 18) });
  const g = sheet.getContext('2d');
  g.fillStyle = '#fff';
  g.fillRect(0, 0, sheet.width, sheet.height);
  g.font = '13px sans-serif';
  const report = (window.report = []);
  for (const [index, scene] of picked.entries()) {
    const pictures = [];
    let result = null;
    let error = null;
    const begun = performance.now();
    let current = null;
    let latest = 0;
    try {
      await viewer.prepare({ scene: scene.scene }, side);
      viewer.emulator.setFastForwardMultiplier(speed);
      viewer.onFrame = (frame) => (current = latest = frame);
      const playing = viewer.play({ target: { scene: scene.scene }, attacker: side, speed: gameSpeed, music: false });
      playing.then((t) => (result = t), (e) => (error = e.message));
      const start = performance.now();
      while (!error && (scene.loop ? latest < loopFrames : !result) && latest < limit && performance.now() - start < 25000) {
        await nextPaint();
        if (current === null) continue;
        current = null;
        const copy = new OffscreenCanvas(w, h);
        copy.getContext('2d').drawImage(screen, 0, 0, w, h);
        pictures.push(copy);
      }
      if (!result && !error) error = 'NEVER ENDED';
      viewer.cancel();
    } catch (e) {
      error = e.message;
    }
    viewer.onFrame = null;
    viewer.emulator.setFastForwardMultiplier(1);
    const y = index * (h + 18);
    const time = scene.loop ? 'loop' : result ? `${result.total} frames` : '';
    g.fillStyle = error ? '#d00' : '#000';
    g.fillText(`${scene.scene} ${scene.group} / ${scene.name}: ${time} ${error ?? ''}`, 2, y + 13);
    for (let i = 0; i < Math.min(cols, pictures.length); i++)
      g.drawImage(pictures[Math.round((i * (pictures.length - 1)) / Math.max(1, Math.min(cols, pictures.length) - 1))], i * (w + 2), y + 17);
    report.push([scene.scene, result?.total ?? null, error, Math.round(performance.now() - begun)]);
  }
  // The page's own rules for its canvas are !important.
  sheet.style.cssText = 'position:absolute;top:0;left:0;width:100%;z-index:99;background:#fff;aspect-ratio:auto!important;border-radius:0';
  document.body.append(sheet);
  return report;
}

Object.assign(window, { review });
