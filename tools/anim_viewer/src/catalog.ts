import type { Side, Speed, Target, Timing } from './viewer';

/** A page of the viewer. */
export type Category = {
  id: string;
  name: string;
  about: string;
  /** What has happened when the counted time is over, e.g. "You can act". */
  until: string;
};

/** One animation. Moves like Fly have one entry per part. */
export type Entry = {
  key: string;
  category: string;
  /** Heading it's listed under. Moves have none. */
  group: string;
  /** For a move, its name plus the part, e.g. "Fly · Set Up". */
  name: string;
  target: Target;
  /** Has a shorter version for GAME SPEED: FAST. */
  fast: boolean;
  /** Can be shown for either side of a battle. */
  sides: boolean;
  /** Goes on until something else is played, so it has no duration. */
  loop: boolean;
  /** "Unused": the game has it but never starts it. */
  tag: string;
  note: string;
};

/** A time and the ROM build it was measured in. */
export type Measured = Timing & { rom: string };
export type Results = Record<string, Measured>;

export const MOVES = 'moves';

export type SortBy = 'duration' | 'name' | 'order';
export type Sort = { by: SortBy; descending: boolean };

/** Which of a row's times in timings.json applies. */
export type Slot = Side | `${Side}Fast`;
const SLOTS = ['player', 'opponent', 'playerFast', 'opponentFast'] as const;
export function slotFor(entry: Entry, side: Side, speed: Speed): Slot {
  const shown = entry.sides ? side : 'player';
  // Without a fast version, the normal one plays at either speed.
  return speed === 'fast' && entry.fast ? `${shown}Fast` : shown;
}
/** The GAME SPEED it's played at. With one version only, everything but moves is at FAST, for its text. */
export const speedFor = (entry: Entry, speed: Speed): Speed =>
  entry.fast || entry.category === MOVES ? speed : 'fast';
export const resultKey = (entry: Entry, side: Side, speed: Speed) => `${entry.key}/${slotFor(entry, side, speed)}`;

async function getList<T>(path: string): Promise<T> {
  const response = await fetch(path);
  if (!response.ok) throw new Error('The list of animations is missing. Run "npm run rom" first, then reload.');
  return response.json();
}

/** The lists build_rom.py makes from the game's source and from scenes.py. */
export async function loadCatalog(): Promise<{ categories: Category[]; entries: Entry[] }> {
  const [moves, { categories, scenes }] = await Promise.all([
    getList<{ move: number; turn: number; name: string; part: string; fast: boolean }[]>('/moves.json'),
    getList<{ categories: Category[]; scenes: (Omit<Entry, 'target'> & { scene: number })[] }>('/scenes.json'),
  ]);
  return {
    categories: [
      { id: MOVES, name: 'Attack animations', about: 'Every move, as it plays in battle.', until: 'Game moves on' },
      ...categories,
    ],
    entries: [
      ...moves.map(({ move, turn, name, part, fast }) => ({
        key: `${move}-${turn}`,
        category: MOVES,
        group: '',
        name: part ? `${name} · ${part}` : name,
        target: { move, turn },
        fast,
        sides: true,
        loop: false,
        tag: '',
        note: '',
      })),
      ...scenes.map(({ scene, ...entry }) => ({ ...entry, target: { scene } })),
    ],
  };
}

// "double slap", "Double-Slap" and "doubleslap" are all the same search. Accents don't matter either.
const simplify = (text: string) =>
  text
    .normalize('NFD')
    .toLowerCase()
    .replace(/[^a-z0-9]/g, '');

/** `entries` have to be in their own order: moves by number, scenes as in scenes.py. */
export function filterAndSort(
  entries: Entry[],
  search: string,
  sort: Sort,
  results: Results,
  side: Side,
  speed: Speed,
): Entry[] {
  const wanted = simplify(search);
  const found = entries.filter((entry) => simplify(`${entry.group} ${entry.name}`).includes(wanted));
  if (sort.by === 'order') return sort.descending ? found.reverse() : found;
  const direction = sort.descending ? -1 : 1;
  if (sort.by === 'name') return found.sort((a, b) => a.name.localeCompare(b.name) * direction);

  const time = (entry: Entry) => results[resultKey(entry, side, speed)]?.total;
  return found.sort((a, b) => {
    const [x, y] = [time(a), time(b)];
    if (x === undefined || y === undefined) return Number(x === undefined) - Number(y === undefined); // untimed last
    return (x - y) * direction;
  });
}

// Times are kept in timings.json, through the dev server (timings-file.ts).

export async function loadResults(): Promise<Results> {
  const response = await fetch('/api/timings');
  if (!response.ok) throw new Error('Could not read timings.json.');
  const saved: {
    moves: ({ move: number; turn: number } & Partial<Record<Slot, Measured>>)[];
    scenes: ({ key: string } & Partial<Record<Slot, { frames: number; rom: string }>>)[];
  } = await response.json();
  const results: Results = {};
  for (const row of saved.moves)
    for (const slot of SLOTS)
      if (row[slot]) results[`${row.move}-${row.turn}/${slot}`] = row[slot];
  for (const row of saved.scenes)
    for (const slot of SLOTS) {
      const time = row[slot];
      if (time) results[`${row.key}/${slot}`] = { visual: time.frames, total: time.frames, rom: time.rom };
    }
  return results;
}

export async function saveResult({ key, name, target }: Entry, slot: Slot, measured: Measured) {
  const which = 'move' in target ? { ...target, name } : { scene: key };
  const response = await fetch('/api/timings', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify([{ ...which, slot, ...measured }]),
  }).catch(() => null);
  if (!response?.ok) throw new Error('Could not save the time to timings.json. Is "npm run dev" still running?');
}
