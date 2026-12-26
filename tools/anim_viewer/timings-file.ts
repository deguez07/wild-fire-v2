import { existsSync, readFileSync, renameSync, writeFileSync } from 'node:fs';
import type { Plugin } from 'vite';

// A web page can't write files, so the dev server does it: GET /api/timings
// returns timings.json and POST /api/timings merges new measurements into it.

// The attacking side, and whether GAME SPEED was FAST.
const SLOTS = ['player', 'opponent', 'playerFast', 'opponentFast'] as const;
type Slot = (typeof SLOTS)[number];
type Measured = { visual: number; total: number; rom: string };
type Row = { move: number; turn: number; name: string } & Partial<Record<Slot, Measured>>;
/** Everything that isn't a move. It only has one count of frames. */
type SceneRow = { key: string } & Partial<Record<Slot, { frames: number; rom: string }>>;
type Update = ({ move: number; turn: number; name: string } | { scene: string }) & { slot: Slot } & Measured;
type Content = { moves: Row[]; scenes: SceneRow[] };

const isCount = (value: unknown) => Number.isInteger(value) && (value as number) >= 0;

function isUpdate(value: any): value is Update {
  const named =
    typeof value?.scene === 'string' ||
    ([value?.move, value?.turn].every(isCount) && typeof value.name === 'string');
  return (
    named && [value.visual, value.total].every(isCount) && SLOTS.includes(value.slot) && typeof value.rom === 'string'
  );
}

export function timingsFile(path: string): Plugin {
  const read = (): Content => {
    const { moves = [], scenes = [] } = existsSync(path) ? JSON.parse(readFileSync(path, 'utf8')) : {};
    return { moves, scenes };
  };

  function merge(updates: Update[]) {
    const saved = read();
    const moves = new Map(saved.moves.map((row) => [`${row.move}-${row.turn}`, row]));
    const scenes = new Map(saved.scenes.map((row) => [row.key, row]));
    for (const update of updates) {
      const { slot, visual, total, rom } = update;
      if ('scene' in update) {
        scenes.set(update.scene, { ...scenes.get(update.scene), key: update.scene, [slot]: { frames: total, rom } });
      } else {
        const { move, turn, name } = update;
        const key = `${move}-${turn}`;
        moves.set(key, { ...moves.get(key), move, turn, name, [slot]: { visual, total, rom } });
      }
    }
    // One line per animation keeps git diffs readable.
    const moveLines = [...moves.values()]
      .sort((a, b) => a.move - b.move || a.turn - b.turn)
      .map(({ move, turn, name, player, opponent, playerFast, opponentFast }) =>
        JSON.stringify({ move, turn, name, player, opponent, playerFast, opponentFast }),
      );
    const sceneLines = [...scenes.values()]
      .sort((a, b) => (a.key < b.key ? -1 : 1))
      .map(({ key, player, opponent, playerFast, opponentFast }) =>
        JSON.stringify({ key, player, opponent, playerFast, opponentFast }),
      );
    const text = `{\n"framesPerSecond": 59.7275,\n"moves": [\n${moveLines.join(',\n')}\n],\n"scenes": [\n${sceneLines.join(',\n')}\n]\n}\n`;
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
