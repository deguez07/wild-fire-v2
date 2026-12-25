import { useEffect, useMemo, useRef, useState } from 'react';
import {
  SORTS,
  filterAndSort,
  loadEntries,
  loadResults,
  resultKey,
  saveResult,
  slotFor,
  type Entry,
  type Results,
  type Sort,
  type SortBy,
} from './moves';
import { Cancelled, GBA_FPS, Viewer, type Side, type Speed } from './viewer';

const seconds = (frames: number) => `${(frames / GBA_FPS).toFixed(2)} s`;
const change = (from: number, to: number) => {
  const percent = Math.round((to / from - 1) * 100);
  return percent === 0 ? 'same' : `${percent > 0 ? '+' : '−'}${Math.abs(percent)}%`;
};

type Batch = { done: number; total: number };

export function App() {
  const canvas = useRef<HTMLCanvasElement>(null);
  const [viewer, setViewer] = useState<Viewer | null>(null);
  const [entries, setEntries] = useState<Entry[]>([]);
  const [error, setError] = useState<string | null>(null);
  const [side, setSide] = useState<Side>('player');
  const [speed, setSpeed] = useState<Speed>('normal');
  const [muted, setMuted] = useState(false);
  const [music, setMusic] = useState(true);
  const [selected, setSelected] = useState<Entry | null>(null);
  const [playing, setPlaying] = useState(false);
  const [batch, setBatch] = useState<Batch | null>(null);
  const [results, setResults] = useState<Results>({});
  const [search, setSearch] = useState('');
  const [onlyFast, setOnlyFast] = useState(false);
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

  const fastCount = entries.filter((entry) => entry.fast).length;
  const listed = useMemo(() => (onlyFast ? entries.filter((entry) => entry.fast) : entries), [entries, onlyFast]);
  const shown = useMemo(
    () => filterAndSort(listed, search, sort, results, side, speed),
    [listed, search, sort, results, side, speed],
  );
  const timingOf = (entry: Entry, at: Speed = speed) => results[resultKey(entry, side, at)];
  // A time from an earlier build of the game is still shown, but counts as due.
  const isCurrent = (entry: Entry) => timingOf(entry)?.rom === viewer?.romHash;
  const due = listed.filter((entry) => !isCurrent(entry));
  const someOutdated = due.some((entry) => timingOf(entry));
  const longest = Math.max(1, ...listed.map((entry) => Math.max(timingOf(entry)?.total ?? 0, timingOf(entry, 'normal')?.total ?? 0)));

  async function measure(entry: Entry, attacker: Side, at: Speed) {
    const timing = await viewer!.play({ move: entry.move, turn: entry.turn, attacker, speed: at, music });
    const key = resultKey(entry, attacker, at);
    // Repeats can differ by a frame. Keeping the first time stops the file from
    // changing every time something is played.
    if (results[key]?.rom === viewer!.romHash) return;
    const measured = { ...timing, rom: viewer!.romHash };
    setResults((old) => ({ ...old, [key]: measured }));
    saveResult(entry, slotFor(entry, attacker, at), measured).catch((e: Error) => setError(e.message));
  }

  function sortBy(by: SortBy) {
    // Pressing the active one again reverses it.
    setSort((old) => ({ by, descending: old.by === by ? !old.descending : by === 'duration' }));
  }

  async function play(entry: Entry, attacker: Side, at: Speed) {
    if (!viewer) return;
    viewer.cancel(); // also ends a running batch
    viewer.setTurbo(false);
    setBatch(null);
    setSelected(entry);
    setPlaying(true);
    setError(null);
    try {
      await measure(entry, attacker, at);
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
    viewer.setTurbo(true);
    setPlaying(false);
    setSelected(null);
    setError(null);
    const failed: string[] = [];
    for (const [done, entry] of due.entries()) {
      setBatch({ done, total: due.length });
      try {
        await measure(entry, side, speed);
      } catch (e) {
        if (e instanceof Cancelled) return;
        failed.push(entry.name);
      }
    }
    viewer.setTurbo(false);
    setBatch(null);
    if (failed.length) setError(`Could not time: ${failed.join(', ')}.`);
  }

  function stopTiming() {
    viewer?.cancel();
    viewer?.setTurbo(false);
    setBatch(null);
  }

  function changeSide(next: Side) {
    if (batch) stopTiming();
    setSide(next);
    if (selected) play(selected, next, speed);
  }

  function changeSpeed(next: Speed) {
    if (batch) stopTiming();
    setSpeed(next);
    if (selected) play(selected, side, next);
  }

  const current = selected && timingOf(selected);
  // What to compare with: the normal version, while looking at a fast one.
  const before = selected && speed === 'fast' && selected.fast ? timingOf(selected, 'normal') : undefined;
  const stats = [
    { label: 'Visuals end', now: current?.visual, was: before?.visual },
    { label: 'Game moves on', now: current?.total, was: before?.total },
    {
      label: 'Waiting for sound',
      now: current && current.total - current.visual,
      was: before && before.total - before.visual,
    },
  ];

  const selectedName = selected && (speed === 'fast' && !selected.fast ? `${selected.name} (no fast version yet)` : selected.name);
  let status = 'Pick a move to play it.';
  if (error) status = error;
  else if (!viewer) status = 'Starting the battle…';
  else if (batch) status = `Timing moves at high speed: ${batch.done} of ${batch.total}`;
  else if (selected && playing) status = `Playing ${selectedName}…`;
  else if (selected) status = selectedName!;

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
            {stats.map(({ label, now, was }) => (
              <div key={label}>
                <dt>{label}</dt>
                <dd>{now != null ? seconds(now) : '–'}</dd>
                <small>
                  {now != null ? `${now} frames` : ' '}
                  {now != null && was != null && `, was ${was}${was > 0 ? ` (${change(was, now)})` : ''}`}
                </small>
              </div>
            ))}
          </dl>

          <div className="controls">
            <button disabled={!viewer || !selected} onClick={() => selected && play(selected, side, speed)}>
              Replay
            </button>
            <div className="choices" role="group" aria-label="Game speed">
              <span>Game speed</span>
              {(['normal', 'fast'] as const).map((value) => (
                <button key={value} disabled={!viewer} aria-pressed={speed === value} onClick={() => changeSpeed(value)}>
                  {value === 'fast' ? 'Fast' : 'Normal'}
                </button>
              ))}
            </div>
            <label>
              Attacker{' '}
              <select value={side} disabled={!viewer} onChange={(e) => changeSide(e.target.value as Side)}>
                <option value="player">Player (Charizard)</option>
                <option value="opponent">Opponent (Blastoise)</option>
              </select>
            </label>
            <label>
              <input type="checkbox" checked={music} onChange={(e) => setMusic(e.target.checked)} /> Music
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
            <div className="choices" role="group" aria-label="Sort by">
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
                    {active && (
                      <span aria-label={sort.descending ? 'descending' : 'ascending'}>{sort.descending ? ' ↓' : ' ↑'}</span>
                    )}
                  </button>
                );
              })}
            </div>
            <label>
              <input type="checkbox" checked={onlyFast} onChange={(e) => setOnlyFast(e.target.checked)} /> Only moves with a
              fast version ({fastCount})
            </label>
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
              const timing = timingOf(entry);
              const normal = speed === 'fast' && entry.fast ? timingOf(entry, 'normal') : undefined;
              return (
                <li key={entry.key}>
                  <button aria-current={entry === selected} onClick={() => play(entry, side, speed)}>
                    <span>
                      {entry.name}
                      {entry.fast && <em className="tag">Fast</em>}
                    </span>
                    <span className="time">
                      {timing ? seconds(timing.total) : 'not timed'}
                      {timing && normal && `, was ${seconds(normal.total)} (${change(normal.total, timing.total)})`}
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
          {viewer && shown.length === 0 && <p>No move matches{search && ` “${search}”`}.</p>}
        </section>
      </div>
    </main>
  );
}
