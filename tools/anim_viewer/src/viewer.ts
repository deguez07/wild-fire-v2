import mGBA, { type mGBAEmulator } from '@thenick775/mgba-wasm';

export const GBA_FPS = 16777216 / 280896; // 59.7275

export type Side = 'player' | 'opponent';
/** The game's GAME SPEED setting. Fast uses the shorter animations. */
export type Speed = 'normal' | 'fast';
/** What to play: a move, or a scene from scenes.json. */
export type Target = { move: number; turn: number } | { scene: number };
export type Request = {
  target: Target;
  attacker: Side;
  speed: Speed;
  music: boolean;
  /** Called while the game is taken to where the scene starts, and when it's there. */
  onPreparing?: (preparing: boolean) => void;
};

/** All counts are real GBA frames, measured inside the ROM. */
export type Timing = {
  /** Until nothing is moving on screen any more. */
  visual: number;
  /** Until the game moves on. In a move, that includes the wait for the sound to end. */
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
const FLAG_TRACE = 1 << 2;
const FLAG_LOAD = 1 << 3;

const READY_TIMEOUT = 15_000;
const PLAY_TIMEOUT = 180_000;
const TURBO_PLAY_TIMEOUT = 20_000;
/** Each prepared moment is 400 KB. */
const MAX_PREPARED = 80;

// Turbo is for getting to where an animation starts and for timing many of them. The ROM counts its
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

type Waiting = { scene: number; attacker: number; resolve: (address: number) => void; reject: (error: Error) => void; timer: number };

export class Viewer {
  private nextId = 1;
  private pending: Pending | null = null;
  private waiting: Waiting | null = null;
  private muted = false;
  private wantsTurbo = false;
  private turbo = false; // also on while preparing
  private settledAt = 0;
  private requestOffset = 0;
  /** For dev/review.mjs: when set, called with the number of every frame that's played. */
  onFrame: ((frame: number) => void) | null = null;
  /** The game right after starting, before anything is loaded. */
  private bootState!: Uint8Array;
  /** Moments the game was taken to. Every playback starts from one of them. */
  private readonly prepared = new Map<string, Uint8Array>();
  /** Counts plays, so that an older one notices it was replaced. */
  private turn = 0;

  private constructor(
    private readonly emulator: mGBAEmulator,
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

    const viewer = new Viewer(emulator, romHash);
    emulator.setLogger(({ message }) => {
      const [prefix, tag, ...hex] = message.trim().split(' ');
      if (prefix === 'AV') viewer.hear(tag, hex.map((value) => parseInt(value, 16)));
    });
    emulator.setVolume(0);
    const ready = viewer.untilReady(0, 0, 'The viewer ROM did not start.');
    if (!emulator.loadGame(ROM_PATH)) throw new Error('The emulator could not load the viewer ROM.');
    const address = await ready;
    viewer.requestOffset = STATE_EWRAM + (address - EWRAM_START);
    viewer.bootState = viewer.save();
    if (view(viewer.bootState).getUint32(viewer.requestOffset, true) !== REQUEST_MAGIC)
      throw new Error('The save state has an unexpected layout. The emulator package may have changed.');
    viewer.updateVolume();
    return viewer;
  }

  /** The moment a target starts from. All moves start from the same resting battle. */
  async prepare(target: Target, attacker: Side = 'player', onPreparing?: (preparing: boolean) => void): Promise<Uint8Array> {
    const scene = 'scene' in target ? target.scene : 0;
    const key = scene ? `${scene}/${attacker}` : 'battle';
    const known = this.prepared.get(key);
    if (known) {
      this.prepared.delete(key); // back in as the most recently used
      this.prepared.set(key, known);
      return known;
    }

    const state = this.bootState.slice();
    const data = view(state);
    data.setUint8(this.requestOffset + 8, attacker === 'player' ? 0 : 1);
    data.setUint16(this.requestOffset + 10, FLAG_LOAD, true);
    data.setUint16(this.requestOffset + 12, scene, true);
    onPreparing?.(true);
    this.applyTurbo(true);
    const ready = this.untilReady(scene, attacker === 'player' ? 0 : 1, 'The game did not get to where this animation starts.');
    this.load(state);
    try {
      await ready;
      const saved = this.save();
      this.prepared.set(key, saved);
      if (this.prepared.size > MAX_PREPARED) this.prepared.delete(this.prepared.keys().next().value!);
      return saved;
    } finally {
      // Unless another animation is already being prepared.
      if (!this.waiting) {
        this.applyTurbo(this.wantsTurbo);
        onPreparing?.(false);
      }
    }
  }

  /** Plays one animation. Starting another one cancels it. */
  async play({ target, attacker, speed, music, onPreparing }: Request): Promise<Timing> {
    this.cancel();
    const turn = this.turn;
    const start = await this.prepare(target, attacker, onPreparing);
    if (turn !== this.turn) throw new Cancelled();

    const id = this.nextId;
    this.nextId = (this.nextId % 0xffff) + 1;

    const state = start.slice();
    const data = view(state);
    data.setUint16(this.requestOffset + 4, id, true);
    if ('move' in target) {
      data.setUint16(this.requestOffset + 6, target.move, true);
      data.setUint8(this.requestOffset + 9, target.turn);
    }
    data.setUint8(this.requestOffset + 8, attacker === 'player' ? 0 : 1);
    data.setUint16(this.requestOffset + 10, (speed === 'fast' ? FLAG_FAST : 0) | (music ? 0 : FLAG_NO_MUSIC) | (this.onFrame ? FLAG_TRACE : 0), true);

    return new Promise((resolve, reject) => {
      const timer = window.setTimeout(
        () => this.fail(id, 'The animation never finished.'),
        this.turbo ? TURBO_PLAY_TIMEOUT : PLAY_TIMEOUT,
      );
      this.pending = { id, resolve, reject, timer };

      const load = () => {
        if (this.pending?.id !== id) return;
        if (!this.load(state)) this.fail(id, 'The emulator could not load the game.');
      };
      const wait = this.settledAt - performance.now();
      if (wait > 0) setTimeout(load, wait);
      else load();
    });
  }

  private hear(tag: string, values: number[]) {
    if (tag === 'READY' && this.waiting) {
      const { scene, attacker, resolve, timer } = this.waiting;
      if (values[1] !== scene || values[2] !== attacker) return; // from one that was cancelled
      clearTimeout(timer);
      this.waiting = null;
      resolve(values[0]);
    } else if (tag === 'FRAME') {
      this.onFrame?.(values[0]);
    } else if (tag === 'END') {
      this.finish(values);
    }
  }

  private untilReady(scene: number, attacker: number, problem: string): Promise<number> {
    return new Promise((resolve, reject) => {
      const timer = window.setTimeout(() => {
        this.waiting = null;
        reject(new Error(problem));
      }, READY_TIMEOUT);
      this.waiting = { scene, attacker, resolve, reject, timer };
    });
  }

  private save(): Uint8Array {
    this.emulator.pauseGame();
    if (!this.emulator.saveStateSlot(STATE_SLOT, 0)) throw new Error('The emulator could not save its state.');
    const state: Uint8Array = this.emulator.FS.readFile(STATE_PATH);
    this.emulator.resumeGame();
    if (state.length !== STATE_SIZE)
      throw new Error('The save state has an unexpected layout. The emulator package may have changed.');
    return state;
  }

  private load(state: Uint8Array): boolean {
    this.emulator.pauseGame();
    this.emulator.FS.writeFile(STATE_PATH, state);
    const loaded = this.emulator.loadStateSlot(STATE_SLOT, 0);
    this.emulator.resumeGame();
    return loaded;
  }

  cancel() {
    this.turn++;
    if (this.waiting) {
      clearTimeout(this.waiting.timer);
      this.waiting.reject(new Cancelled());
      this.waiting = null;
    }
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
    this.wantsTurbo = turbo;
    this.applyTurbo(turbo);
  }

  private applyTurbo(turbo: boolean) {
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
