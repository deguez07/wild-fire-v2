import { existsSync, readFileSync, renameSync, writeFileSync } from 'node:fs';
import type { Plugin } from 'vite';

// A web page can't write files, so the dev server does it: GET /api/timings
// returns timings.json and POST /api/timings merges new measurements into it.

// The attacking side, and whether GAME SPEED was FAST.
const SLOTS = ['player', 'opponent', 'playerFast', 'opponentFast'] as const;
type Slot = (typeof SLOTS)[number];
type Measured = { visual: number; total: number; rom: string };
type Row = { move: number; turn: number; name: string } & Partial<Record<Slot, Measured>>;
type Update = { move: number; turn: number; name: string; slot: Slot } & Measured;

const isCount = (value: unknown) => Number.isInteger(value) && (value as number) >= 0;

function isUpdate(value: any): value is Update {
  return (
    [value?.move, value?.turn, value?.visual, value?.total].every(isCount) &&
    SLOTS.includes(value.slot) &&
    typeof value.name === 'string' &&
    typeof value.rom === 'string'
  );
}

export function timingsFile(path: string): Plugin {
  const read = (): Row[] => (existsSync(path) ? JSON.parse(readFileSync(path, 'utf8')).moves : []);

  function merge(updates: Update[]) {
    const rows = new Map(read().map((row) => [`${row.move}-${row.turn}`, row]));
    for (const { move, turn, name, slot, visual, total, rom } of updates) {
      const key = `${move}-${turn}`;
      rows.set(key, { ...rows.get(key), move, turn, name, [slot]: { visual, total, rom } });
    }
    const sorted = [...rows.values()].sort((a, b) => a.move - b.move || a.turn - b.turn);
    // One line per move keeps git diffs readable.
    const lines = sorted.map(({ move, turn, name, player, opponent, playerFast, opponentFast }) =>
      JSON.stringify({ move, turn, name, player, opponent, playerFast, opponentFast }),
    );
    const text = `{\n"framesPerSecond": 59.7275,\n"moves": [\n${lines.join(',\n')}\n]\n}\n`;
    // Written aside and renamed, so an interrupted write can't damage the file.
    writeFileSync(`${path}.tmp`, text);
    renameSync(`${path}.tmp`, path);
  }

  return {
    name: 'timings-file',
    configureServer(server) {
      server.middlewares.use('/api/timings', (request, response) => {
        const reply = (status: number, body: unknown) => {
          response.statusCode = status;
          response.setHeader('Content-Type', 'application/json');
          response.end(JSON.stringify(body));
        };
        const attempt = (action: () => void) => {
          try {
            action();
          } catch (error) {
            reply(500, { error: String(error) });
          }
        };

        if (request.method === 'GET') return attempt(() => reply(200, read()));
        if (request.method !== 'POST') return reply(405, { error: 'Use GET or POST.' });
        // Other websites can't send this type without the browser asking first.
        if (request.headers['content-type'] !== 'application/json') return reply(415, { error: 'Send JSON.' });

        const chunks: Buffer[] = [];
        request.on('data', (chunk) => chunks.push(chunk));
        request.on('end', () =>
          attempt(() => {
            const updates = JSON.parse(Buffer.concat(chunks).toString('utf8'));
            if (!Array.isArray(updates) || !updates.every(isUpdate)) return reply(400, { error: 'Bad measurement.' });
            merge(updates);
            reply(200, { saved: updates.length });
          }),
        );
      });
    },
  };
}
