import { GBA_FPS } from './viewer';

export const seconds = (frames: number) => `${(frames / GBA_FPS).toFixed(2)} s`;

/** 100, 80 -> "−20%" */
export function change(from: number, to: number) {
  const percent = Math.round((to / from - 1) * 100);
  return percent === 0 ? 'same' : `${percent > 0 ? '+' : '−'}${Math.abs(percent)}%`;
}
