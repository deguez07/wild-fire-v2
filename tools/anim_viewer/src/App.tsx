import { useEffect, useMemo, useRef, useState } from 'react';
import {
  SORTS,
  filterAndSort,
  loadEntries,
  loadResults,
  resultKey,
  saveResult,
  type Entry,
  type Results,
  type Sort,
  type SortBy,
} from './moves';
import { Cancelled, GBA_FPS, Viewer, type Side } from './viewer';

const seconds = (frames: number) => `${(frames / GBA_FPS).toFixed(2)} s`;

type Batch = { done: number; total: number };

export function App() {
  const canvas = useRef<HTMLCanvasElement>(null);
  const [viewer, setViewer] = useState<Viewer | null>(null);
  const [entries, setEntries] = useState<Entry[]>([]);
  const [error, setError] = useState<string | null>(null);
  const [side, setSide] = useState<Side>('player');
  const [muted, setMuted] = useState(false);
  const [selected, setSelected] = useState<Entry | null>(null);
  const [playing, setPlaying] = useState(false);
  const [batch, setBatch] = useState<Batch | null>(null);
  const [results, setResults] = useState<Results>({});
  const [search, setSearch] = useState('');
  const [sort, setSort] = useState<Sort>({ by: 'duration', descending: true });

  useEffect(() => {
    Promise.all([loadEntries(), loadResults(), Viewer.start(canvas.current!)]).then(
      ([list, saved, started]) => {
        setEntries(list);
        setResults(saved);
        setViewer(started);
      },
      (e: Error) => setError(e.message),
    );
  }, []);

  useEffect(() => viewer?.setMuted(muted), [viewer, muted]);

  const shown = useMemo(
    () => filterAndSort(entries, search, sort, results, side),
    [entries, search, sort, results, side],
  );
  // A time from an earlier build of the game is still shown, but counts as due.
  const isCurrent = (entry: Entry) => results[resultKey(entry, side)]?.rom === viewer?.romHash;
  const due = entries.filter((entry) => !isCurrent(entry));
  const someOutdated = due.some((entry) => results[resultKey(entry, side)]);
  const longest = Math.max(1, ...entries.map((entry) => results[resultKey(entry, side)]?.total ?? 0));

  async function measure(entry: Entry, attacker: Side) {
    const timing = await viewer!.play({ move: entry.move, turn: entry.turn, attacker });
    const key = resultKey(entry, attacker);
    // Repeats can differ by a frame. Keeping the first time stops the file from
    // changing every time something is played.
    if (results[key]?.rom === viewer!.romHash) return;
    const measured = { ...timing, rom: viewer!.romHash };
    setResults((old) => ({ ...old, [key]: measured }));
    saveResult(entry, attacker, measured).catch((e: Error) => setError(e.message));
  }

  function sortBy(by: SortBy) {
    // Pressing the active one again reverses it.
    setSort((old) => ({ by, descending: old.by === by ? !old.descending : by === 'duration' }));
  }

  async function play(entry: Entry, attacker: Side) {
    if (!viewer) return;
    viewer.cancel(); // also ends a running batch
    viewer.setFast(false);
    setBatch(null);
    setSelected(entry);
    setPlaying(true);
    setError(null);
    try {
      await measure(entry, attacker);
      setPlaying(false);
    } catch (e) {
      if (e instanceof Cancelled) return; // whatever cancelled it owns the screen now
      setError((e as Error).message);
      setPlaying(false);
    }
  }

  async function timeAll() {
    if (!viewer) return;
    viewer.cancel();
    viewer.setFast(true);
    setPlaying(false);
    setSelected(null);
    setError(null);
    const failed: string[] = [];
    for (const [done, entry] of due.entries()) {
      setBatch({ done, total: due.length });
      try {
        await measure(entry, side);
      } catch (e) {
        if (e instanceof Cancelled) return;
        failed.push(entry.name);
      }
    }
    viewer.setFast(false);
    setBatch(null);
    if (failed.length) setError(`Could not time: ${failed.join(', ')}.`);
  }

  function stopTiming() {
    viewer?.cancel();
    viewer?.setFast(false);
    setBatch(null);
  }

  function changeSide(next: Side) {
    if (batch) stopTiming();
    setSide(next);
    if (selected) play(selected, next);
  }

  const current = selected && results[resultKey(selected, side)];

  let status = 'Pick a move to play it.';
  if (error) status = error;
  else if (!viewer) status = 'Starting the battle…';
  else if (batch) status = `Timing moves at high speed: ${batch.done} of ${batch.total}`;
  else if (selected && playing) status = `Playing ${selected.name}…`;
  else if (selected) status = selected.name;

  return (
    <main>
      <h1>Wild Fire animation viewer</h1>

      <div className="layout">
        <section className="stage">
          <canvas ref={canvas} width={240} height={160} />
          <p className={error ? 'status error' : 'status'} role="status">
            {status}
          </p>

          <dl className="timing">
            <div>
              <dt>Visuals end</dt>
              <dd>{current ? seconds(current.visual) : '–'}</dd>
              <small>{current ? `${current.visual} frames` : ' '}</small>
            </div>
            <div>
              <dt>Game moves on</dt>
              <dd>{current ? seconds(current.total) : '–'}</dd>
              <small>{current ? `${current.total} frames` : ' '}</small>
            </div>
            <div>
              <dt>Waiting for sound</dt>
              <dd>{current ? seconds(current.total - current.visual) : '–'}</dd>
              <small>{current ? `${current.total - current.visual} frames` : ' '}</small>
            </div>
          </dl>

          <div className="controls">
            <button disabled={!viewer || !selected} onClick={() => selected && play(selected, side)}>
              Replay
            </button>
            <label>
              Attacker{' '}
              <select value={side} disabled={!viewer} onChange={(e) => changeSide(e.target.value as Side)}>
                <option value="player">Player (Charizard)</option>
                <option value="opponent">Opponent (Blastoise)</option>
              </select>
            </label>
            <label>
              <input type="checkbox" checked={muted} onChange={(e) => setMuted(e.target.checked)} /> Mute
            </label>
          </div>
        </section>

        <section className="moves">
          <div className="filters">
            <input
              type="search"
              placeholder="Search moves"
              aria-label="Search moves"
              value={search}
              onChange={(e) => setSearch(e.target.value)}
            />
            <div className="sorts" role="group" aria-label="Sort by">
              <span>Sort by</span>
              {(Object.keys(SORTS) as SortBy[]).map((by) => {
                const active = sort.by === by;
                return (
                  <button
                    key={by}
                    aria-pressed={active}
                    title={active ? 'Press again to reverse' : undefined}
                    onClick={() => sortBy(by)}
                  >
                    {SORTS[by]}
                    {active && <span aria-label={sort.descending ? 'descending' : 'ascending'}>{sort.descending ? ' ↓' : ' ↑'}</span>}
                  </button>
                );
              })}
            </div>
          </div>

          {batch ? (
            <button className="time-all" onClick={stopTiming}>
              Stop timing
            </button>
          ) : (
            viewer &&
            due.length > 0 && (
              <button className="time-all" onClick={timeAll}>
                {someOutdated
                  ? `The game changed: re-time ${due.length} animations`
                  : `Time the ${due.length} animations without a time`}
              </button>
            )
          )}

          <p className="legend">
            <span>
              {shown.length} of {entries.length} animations
            </span>
            <span>
              <i className="visual" /> Visuals
            </span>
            <span>
              <i className="sound" /> Waiting for sound
            </span>
          </p>

          <ul>
            {shown.map((entry) => {
              const timing = results[resultKey(entry, side)];
              return (
                <li key={entry.key}>
                  <button aria-current={entry === selected} onClick={() => play(entry, side)}>
                    <span>{entry.name}</span>
                    <span className="time">
                      {timing ? seconds(timing.total) : 'not timed'}
                      {timing && !isCurrent(entry) && ' (older build)'}
                    </span>
                    <span className="bar" aria-hidden="true">
                      {timing && (
                        <>
                          <i className="visual" style={{ width: `${(timing.visual / longest) * 100}%` }} />
                          <i
                            className="sound"
                            style={{ width: `${((timing.total - timing.visual) / longest) * 100}%` }}
                          />
                        </>
                      )}
                    </span>
                  </button>
                </li>
              );
            })}
          </ul>
          {viewer && shown.length === 0 && <p>No move matches “{search}”.</p>}
        </section>
      </div>
    </main>
  );
}
