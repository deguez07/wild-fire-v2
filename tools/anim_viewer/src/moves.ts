import type { Side, Timing } from './viewer';

/** One animation. Moves like Fly have one entry per part. */
export type Entry = {
  key: string;
  move: number;
  turn: number;
  /** Move name plus the part, e.g. "Fly · Set Up". */
  name: string;
};

/** A time and the ROM build it was measured in. */
export type Measured = Timing & { rom: string };
export type Results = Record<string, Measured>;

export const SORTS = { duration: 'Duration', name: 'Name', number: 'Number' } as const;
export type SortBy = keyof typeof SORTS;
export type Sort = { by: SortBy; descending: boolean };

export const resultKey = (entry: Entry, side: Side) => `${entry.key}/${side}`;

/** The list build_rom.py takes from the game's source. */
export async function loadEntries(): Promise<Entry[]> {
  const response = await fetch('/moves.json');
  if (!response.ok) throw new Error('The move list is missing. Run "npm run rom" first, then reload.');
  const moves: { move: number; turn: number; name: string; part: string }[] = await response.json();
  return moves.map(({ move, turn, name, part }) => ({
    key: `${move}-${turn}`,
    move,
    turn,
    name: part ? `${name} · ${part}` : name,
  }));
}

// "double slap", "Double-Slap" and "doubleslap" are all the same search.
const simplify = (text: string) => text.toLowerCase().replace(/[^a-z0-9]/g, '');

export function filterAndSort(entries: Entry[], search: string, sort: Sort, results: Results, side: Side): Entry[] {
  const wanted = simplify(search);
  const found = entries.filter((entry) => simplify(entry.name).includes(wanted));
  const direction = sort.descending ? -1 : 1;
  if (sort.by === 'number') return found.sort((a, b) => (a.move - b.move || a.turn - b.turn) * direction);
  if (sort.by === 'name') return found.sort((a, b) => a.name.localeCompare(b.name) * direction);

  const time = (entry: Entry) => results[resultKey(entry, side)]?.total;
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
  const rows: ({ move: number; turn: number } & Partial<Record<Side, Measured>>)[] = await response.json();
  const results: Results = {};
  for (const row of rows)
    for (const side of ['player', 'opponent'] as const)
      if (row[side]) results[`${row.move}-${row.turn}/${side}`] = row[side];
  return results;
}

export async function saveResult({ move, turn, name }: Entry, side: Side, measured: Measured) {
  const response = await fetch('/api/timings', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify([{ move, turn, name, side, ...measured }]),
  }).catch(() => null);
  if (!response?.ok) throw new Error('Could not save the time to timings.json. Is "npm run dev" still running?');
}
