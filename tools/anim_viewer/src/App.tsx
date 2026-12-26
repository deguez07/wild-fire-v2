import { useEffect, useRef, useState, useSyncExternalStore } from 'react';
import { AnimationList } from './AnimationList';
import {
  MOVES,
  loadCatalog,
  loadResults,
  resultKey,
  saveResult,
  slotFor,
  speedFor,
  type Category,
  type Entry,
  type Results,
} from './catalog';
import { change, seconds } from './format';
import { Cancelled, Viewer, type Side, type Speed } from './viewer';

type Batch = { done: number; total: number };

// Each category is a page with its own address, such as #/menus. The game screen
// stays, because the emulator can only be started once per page load.
const pageInAddress = () => location.hash.replace(/^#\//, '') || MOVES;
function watchAddress(onChange: () => void) {
  addEventListener('hashchange', onChange);
  return () => removeEventListener('hashchange', onChange);
}

export function App() {
  const canvas = useRef<HTMLCanvasElement>(null);
  const [viewer, setViewer] = useState<Viewer | null>(null);
  const [categories, setCategories] = useState<Category[]>([]);
  const [entries, setEntries] = useState<Entry[]>([]);
  const [error, setError] = useState<string | null>(null);
  const [side, setSide] = useState<Side>('player');
  const [speed, setSpeed] = useState<Speed>('normal');
  const [muted, setMuted] = useState(false);
  const [music, setMusic] = useState(true);
  const [selected, setSelected] = useState<Entry | null>(null);
  const [playing, setPlaying] = useState(false);
  const [preparing, setPreparing] = useState(false);
  const [batch, setBatch] = useState<Batch | null>(null);
  const [results, setResults] = useState<Results>({});
  const page = useSyncExternalStore(watchAddress, pageInAddress);
  const category = categories.find(({ id }) => id === page) ?? categories[0];

  useEffect(() => {
    Promise.all([loadCatalog(), loadResults(), Viewer.start(canvas.current!)]).then(
      ([catalog, saved, started]) => {
        setCategories(catalog.categories);
        setEntries(catalog.entries);
        setResults(saved);
        setViewer(started);
      },
      (e: Error) => setError(e.message),
    );
  }, []);

  useEffect(() => viewer?.setMuted(muted), [viewer, muted]);

  // What was playing belongs to the page that was left.
  useEffect(() => {
    viewer?.cancel();
    viewer?.setTurbo(false);
    setBatch(null);
    setPlaying(false);
    setPreparing(false);
    setSelected(null);
    setError(null);
  }, [viewer, category?.id]);

  async function measure(entry: Entry, attacker: Side, at: Speed) {
    const slot = slotFor(entry, attacker, at);
    const timing = await viewer!.play({
      target: entry.target,
      attacker: entry.sides ? attacker : 'player',
      speed: speedFor(entry, at),
      music,
      onPreparing: setPreparing,
    });
    const key = resultKey(entry, attacker, at);
    // Repeats can differ by a frame. Keeping the first time stops the file from
    // changing every time something is played.
    if (entry.loop || results[key]?.rom === viewer!.romHash) return;
    const measured = { ...timing, rom: viewer!.romHash };
    setResults((old) => ({ ...old, [key]: measured }));
    saveResult(entry, slot, measured).catch((e: Error) => setError(e.message));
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

  async function timeAll(due: Entry[]) {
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
    setPreparing(false);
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

  const onMoves = category?.id === MOVES;
  const pageEntries = entries.filter((entry) => entry.category === category?.id);
  const hasSpeeds = pageEntries.some((entry) => entry.fast);
  const current = selected && !selected.loop ? results[resultKey(selected, side, speed)] : undefined;
  // What to compare with: the normal version, while looking at a fast one.
  const before = selected && speed === 'fast' && selected.fast ? results[resultKey(selected, side, 'normal')] : undefined;
  const stats = onMoves
    ? [
        { label: 'Visuals end', now: current?.visual, was: before?.visual },
        { label: category.until, now: current?.total, was: before?.total },
        {
          label: 'Waiting for sound',
          now: current && current.total - current.visual,
          was: before && before.total - before.visual,
        },
      ]
    : [{ label: category?.until ?? 'Duration', now: current?.total, was: before?.total }];

  let selectedName = selected && (selected.group ? `${selected.group} · ${selected.name}` : selected.name);
  if (selected && hasSpeeds && speed === 'fast' && !selected.fast)
    selectedName += selected.tag === 'Instant' ? ' (instant, nothing to shorten)' : ' (no fast version yet)';
  let status = 'Pick an animation to play it.';
  if (error) status = error;
  else if (!viewer) status = 'Starting the game…';
  else if (batch) status = `Timing at high speed: ${batch.done} of ${batch.total}`;
  else if (selected && preparing) status = `Getting ready to play ${selectedName}…`;
  else if (selected && playing) status = `Playing ${selectedName}…`;
  else if (selected) status = selected.loop ? `Playing ${selectedName}…` : selectedName!;

  return (
    <main>
      <header>
        <h1>Wild Fire animation viewer</h1>
        <nav aria-label="Categories">
          {categories.map(({ id, name }) => (
            <a key={id} href={`#/${id}`} aria-current={id === category?.id ? 'page' : undefined}>
              {name} <small>{entries.filter((entry) => entry.category === id).length}</small>
            </a>
          ))}
        </nav>
      </header>

      <div className="layout">
        <section className="stage">
          <div className="screen">
            <canvas ref={canvas} width={240} height={160} />
            {(preparing || !selected) && <div className="cover" />}
          </div>
          <p className={error ? 'status error' : 'status'} role="status">
            {status}
          </p>

          <dl className="timing">
            {stats.map(({ label, now, was }) => (
              <div key={label}>
                <dt>{label}</dt>
                <dd>{now != null ? seconds(now) : '–'}</dd>
                <small>
                  {now != null ? `${now} frames` : selected?.loop ? 'No fixed length' : ' '}
                  {now != null && was != null && `, was ${was}${was > 0 ? ` (${change(was, now)})` : ''}`}
                </small>
              </div>
            ))}
          </dl>

          <div className="controls">
            <button disabled={!viewer || !selected} onClick={() => selected && play(selected, side, speed)}>
              Replay
            </button>
            {hasSpeeds && (
              <div className="choices" role="group" aria-label="Game speed">
                <span>Game speed</span>
                {(['normal', 'fast'] as const).map((value) => (
                  <button
                    key={value}
                    disabled={!viewer}
                    aria-pressed={speed === value}
                    onClick={() => changeSpeed(value)}
                  >
                    {value === 'fast' ? 'Fast' : 'Normal'}
                  </button>
                ))}
              </div>
            )}
            {pageEntries.some((entry) => entry.sides) && (
              <label>
                {onMoves ? 'Attacker' : 'Side'}{' '}
                <select
                  value={side}
                  disabled={!viewer || (selected != null && !selected.sides)}
                  onChange={(e) => changeSide(e.target.value as Side)}
                >
                  <option value="player">Player{onMoves && ' (Charizard)'}</option>
                  <option value="opponent">Opponent{onMoves && ' (Blastoise)'}</option>
                </select>
              </label>
            )}
            <label>
              <input type="checkbox" checked={music} onChange={(e) => setMusic(e.target.checked)} /> Music
            </label>
            <label>
              <input type="checkbox" checked={muted} onChange={(e) => setMuted(e.target.checked)} /> Mute
            </label>
          </div>
        </section>

        {category && (
          <AnimationList
            key={category.id}
            category={category}
            entries={pageEntries}
            results={results}
            side={side}
            speed={speed}
            selected={selected}
            romHash={viewer?.romHash}
            onPlay={(entry) => play(entry, side, speed)}
            timing={(due, outdated) =>
              batch ? (
                <button className="time-all" onClick={stopTiming}>
                  Stop timing
                </button>
              ) : (
                viewer &&
                due.length > 0 && (
                  <button className="time-all" onClick={() => timeAll(due)}>
                    {outdated
                      ? `The game changed: re-time ${due.length} animations`
                      : `Time the ${due.length} animations without a time`}
                  </button>
                )
              )
            }
          />
        )}
      </div>
    </main>
  );
}
