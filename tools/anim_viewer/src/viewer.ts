import mGBA, { type mGBAEmulator } from '@thenick775/mgba-wasm';

export const GBA_FPS = 16777216 / 280896; // 59.7275

export type Side = 'player' | 'opponent';
/** The game's GAME SPEED setting. Fast uses the shorter animations. */
export type Speed = 'normal' | 'fast';
export type Request = { move: number; turn: number; attacker: Side; speed: Speed; music: boolean };

/** All counts are real GBA frames, measured inside the ROM. */
export type Timing = {
  /** Until nothing is moving on screen any more. */
  visual: number;
  /** Until the battle moves on, including the wait for the sound to end. */
  total: number;
};

const ROM_PATH = '/data/games/anim_viewer.gba';
const STATE_PATH = '/data/states/anim_viewer.ss1';
const STATE_SLOT = 1;

// A raw mGBA save state holds the GBA's EWRAM at this offset.
const STATE_SIZE = 0x61000;
const STATE_EWRAM = 0x21000;
const EWRAM_START = 0x02000000;

// struct AnimViewerRequest in rom/anim_viewer.inc.c
const REQUEST_MAGIC = 0x57564e41;
const FLAG_FAST = 1 << 0;
const FLAG_NO_MUSIC = 1 << 1;

const READY_TIMEOUT = 30_000;
const PLAY_TIMEOUT = 60_000;
const TURBO_PLAY_TIMEOUT = 10_000;

// Turbo is for the battle intro and for timing many moves. The ROM counts its
// own frames, so the speed doesn't change the times.
//
// It has to run unpaced (timestepSync off). When paced, the emulator adds up the
// time it couldn't keep up with, and later races through normal playback to catch up.
const TURBO_FRAMESKIP = 32;
const SETTLE_MS = 100; // it still catches up for a moment after switching back

function setEmulatorSpeed(emulator: mGBAEmulator, turbo: boolean) {
  emulator.setCoreSettings({ timestepSync: !turbo });
  emulator.setFastForwardMultiplier(turbo ? TURBO_FRAMESKIP : 1);
}

type Pending = {
  id: number;
  resolve: (timing: Timing) => void;
  reject: (error: Error) => void;
  timer: number;
};

export class Viewer {
  private nextId = 1;
  private pending: Pending | null = null;
  private muted = false;
  private turbo = true; // as start() leaves it
  private settledAt = 0;

  private constructor(
    private readonly emulator: mGBAEmulator,
    /** The battle at rest. Every playback starts from this exact moment. */
    private readonly restState: Uint8Array,
    private readonly requestOffset: number,
    /** Start of the ROM's SHA-1. Changes whenever the game does. */
    readonly romHash: string,
  ) {}

  static async start(canvas: HTMLCanvasElement): Promise<Viewer> {
    if (!crossOriginIsolated)
      throw new Error('The page is missing the cross-origin isolation headers. Start it with "npm run dev".');

    const response = await fetch('/anim_viewer.gba');
    if (!response.ok) throw new Error('The viewer ROM is missing. Run "npm run rom" first, then reload.');
    const rom = new Uint8Array(await response.arrayBuffer());
    const digest = new Uint8Array(await crypto.subtle.digest('SHA-1', rom));
    const romHash = Array.from(digest.slice(0, 4), (byte) => byte.toString(16).padStart(2, '0')).join('');

    const emulator = await mGBA({ canvas });
    await emulator.FSInit();
    emulator.setCoreSettings({
      autoSaveStateEnable: false,
      restoreAutoSaveStateOnLoad: false,
      rewindEnable: false,
    });
    emulator.toggleInput(false);
    emulator.FS.writeFile(ROM_PATH, rom);

    let viewer: Viewer | null = null;
    const requestAddress = await new Promise<number>((resolve, reject) => {
      const timer = setTimeout(() => reject(new Error('The viewer ROM did not reach the battle.')), READY_TIMEOUT);
      emulator.setLogger(({ message }) => {
        const [prefix, tag, ...hex] = message.trim().split(' ');
        if (prefix !== 'AV') return;
        const values = hex.map((value) => parseInt(value, 16));
        if (tag === 'READY') {
          clearTimeout(timer);
          resolve(values[0]);
        } else if (tag === 'END') {
          viewer?.finish(values);
        }
      });
      emulator.setVolume(0);
      if (!emulator.loadGame(ROM_PATH)) reject(new Error('The emulator could not load the viewer ROM.'));
      setEmulatorSpeed(emulator, true);
    });

    emulator.pauseGame();
    const saved = emulator.saveStateSlot(STATE_SLOT, 0);
    if (!saved) throw new Error('The emulator could not save its state.');
    const restState: Uint8Array = emulator.FS.readFile(STATE_PATH);
    const requestOffset = STATE_EWRAM + (requestAddress - EWRAM_START);
    if (restState.length !== STATE_SIZE || view(restState).getUint32(requestOffset, true) !== REQUEST_MAGIC)
      throw new Error('The save state has an unexpected layout. The emulator package may have changed.');
    emulator.resumeGame();

    viewer = new Viewer(emulator, restState, requestOffset, romHash);
    viewer.setTurbo(false);
    return viewer;
  }

  /** Plays one animation. Starting another one cancels it. */
  play({ move, turn, attacker, speed, music }: Request): Promise<Timing> {
    this.cancel();

    const id = this.nextId;
    this.nextId = (this.nextId % 0xffff) + 1;

    const state = this.restState.slice();
    const data = view(state);
    data.setUint16(this.requestOffset + 4, id, true);
    data.setUint16(this.requestOffset + 6, move, true);
    data.setUint8(this.requestOffset + 8, attacker === 'player' ? 0 : 1);
    data.setUint8(this.requestOffset + 9, turn);
    data.setUint16(this.requestOffset + 10, (speed === 'fast' ? FLAG_FAST : 0) | (music ? 0 : FLAG_NO_MUSIC), true);

    return new Promise((resolve, reject) => {
      const timer = window.setTimeout(
        () => this.fail(id, 'The animation never finished.'),
        this.turbo ? TURBO_PLAY_TIMEOUT : PLAY_TIMEOUT,
      );
      this.pending = { id, resolve, reject, timer };

      const load = () => {
        if (this.pending?.id !== id) return;
        this.emulator.pauseGame();
        this.emulator.FS.writeFile(STATE_PATH, state);
        const loaded = this.emulator.loadStateSlot(STATE_SLOT, 0);
        this.emulator.resumeGame();
        if (!loaded) this.fail(id, 'The emulator could not load the battle.');
      };
      const wait = this.settledAt - performance.now();
      if (wait > 0) setTimeout(load, wait);
      else load();
    });
  }

  cancel() {
    if (!this.pending) return;
    clearTimeout(this.pending.timer);
    this.pending.reject(new Cancelled());
    this.pending = null;
  }

  setMuted(muted: boolean) {
    this.muted = muted;
    this.updateVolume();
  }

  /** Runs many times faster than the real game, without sound. */
  setTurbo(turbo: boolean) {
    if (turbo === this.turbo) return;
    this.turbo = turbo;
    this.settledAt = turbo ? 0 : performance.now() + SETTLE_MS;
    setEmulatorSpeed(this.emulator, turbo);
    this.updateVolume();
  }

  private updateVolume() {
    this.emulator.setVolume(this.muted || this.turbo ? 0 : 1);
  }

  private finish([id, , visual, total]: number[]) {
    if (this.pending?.id !== id) return;
    clearTimeout(this.pending.timer);
    this.pending.resolve({ visual, total });
    this.pending = null;
  }

  private fail(id: number, message: string) {
    if (this.pending?.id !== id) return;
    clearTimeout(this.pending.timer);
    this.pending.reject(new Error(message));
    this.pending = null;
  }
}

/** Rejection used when a playback is stopped or replaced by a newer one. */
export class Cancelled extends Error {}

function view(bytes: Uint8Array) {
  return new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
}
