import { useEffect, useMemo, useState, type ReactNode } from 'react';
import { MOVES, filterAndSort, resultKey, type Category, type Entry, type Measured, type Results, type Sort, type SortBy } from './catalog';
import { change, seconds } from './format';
import type { Side, Speed } from './viewer';

type Props = {
  category: Category;
  entries: Entry[];
  results: Results;
  side: Side;
  speed: Speed;
  selected: Entry | null;
  romHash: string | undefined;
  onPlay: (entry: Entry) => void;
  /** The button that times what has no current time, given what's missing one. */
  timing: (due: Entry[], outdated: boolean) => ReactNode;
};

/** A category's page: its animations, with search, filters and sorting. */
export function AnimationList({ category, entries, results, side, speed, selected, romHash, onPlay, timing }: Props) {
  const isMoves = category.id === MOVES;
  const [search, setSearch] = useState('');
  const [onlyFast, setOnlyFast] = useState(false);
  const [hideUnused, setHideUnused] = useState(false);
  const [sort, setSort] = useState<Sort>({ by: isMoves ? 'duration' : 'order', descending: isMoves });

  useEffect(() => {
    document.title = `${category.name} · Wild Fire animation viewer`;
  }, [category]);

  const fastCount = entries.filter((entry) => entry.fast).length;
  const unusedCount = entries.filter((entry) => entry.tag === 'Unused').length;
  const listed = useMemo(
    () => entries.filter((entry) => !(onlyFast && !entry.fast) && !(hideUnused && entry.tag === 'Unused')),
    [entries, onlyFast, hideUnused],
  );
  const shown = useMemo(
    () => filterAndSort(listed, search, sort, results, side, speed),
    [listed, search, sort, results, side, speed],
  );
  const timeOf = (entry: Entry, at: Speed = speed): Measured | undefined => results[resultKey(entry, side, at)];
  // A time from an earlier build of the game is still shown, but counts as due.
  const isCurrent = (entry: Entry) => timeOf(entry)?.rom === romHash;
  const due = listed.filter((entry) => !entry.loop && !isCurrent(entry));
  const longest = Math.max(
    1,
    ...listed.map((entry) => Math.max(timeOf(entry)?.total ?? 0, timeOf(entry, 'normal')?.total ?? 0)),
  );

  function sortBy(by: SortBy) {
    // Pressing the active one again reverses it.
    setSort((old) => ({ by, descending: old.by === by ? !old.descending : by === 'duration' }));
  }

  // Headings only make sense while each group is together.
  const groups = new Map<string, Entry[]>();
  for (const entry of shown) {
    const heading = sort.by === 'order' ? entry.group : '';
    groups.set(heading, [...(groups.get(heading) ?? []), entry]);
  }

  const row = (entry: Entry) => {
    const time = timeOf(entry);
    const normal = speed === 'fast' && entry.fast ? timeOf(entry, 'normal') : undefined;
    return (
      <li key={entry.key}>
        <button aria-current={entry === selected} onClick={() => onPlay(entry)}>
          <span>
            {sort.by !== 'order' && entry.group && <span className="context">{entry.group} · </span>}
            {entry.name}
            {entry.fast && <em className="tag">Fast</em>}
            {entry.tag && <em className="tag quiet">{entry.tag}</em>}
          </span>
          <span className="time">
            {entry.loop ? 'no fixed length' : time ? seconds(time.total) : 'not timed'}
            {time && normal && `, was ${seconds(normal.total)} (${change(normal.total, time.total)})`}
            {time && !entry.loop && !isCurrent(entry) && ' (older build)'}
          </span>
          {entry.note && <small>{entry.note}</small>}
          {!entry.loop && (
            <span className="bar" aria-hidden="true">
              {time && (
                <>
                  <i className="visual" style={{ width: `${(time.visual / longest) * 100}%` }} />
                  <i className="sound" style={{ width: `${((time.total - time.visual) / longest) * 100}%` }} />
                </>
              )}
            </span>
          )}
        </button>
      </li>
    );
  };

  return (
    <section className="animations">
      <h2>{category.name}</h2>
      <p className="about">{category.about}</p>
      <div className="filters">
        <input
          type="search"
          placeholder={isMoves ? 'Search moves' : 'Search this page'}
          aria-label={isMoves ? 'Search moves' : 'Search this page'}
          value={search}
          onChange={(e) => setSearch(e.target.value)}
        />
        <div className="choices" role="group" aria-label="Sort by">
          <span>Sort by</span>
          {(['duration', 'name', 'order'] as const).map((by) => {
            const active = sort.by === by;
            const label = { duration: 'Duration', name: 'Name', order: isMoves ? 'Number' : 'Kind' }[by];
            return (
              <button
                key={by}
                aria-pressed={active}
                title={active ? 'Press again to reverse' : undefined}
                onClick={() => sortBy(by)}
              >
                {label}
                {active && (
                  <span aria-label={sort.descending ? 'descending' : 'ascending'}>{sort.descending ? ' ↓' : ' ↑'}</span>
                )}
              </button>
            );
          })}
        </div>
        {fastCount > 0 && (
          <label>
            <input type="checkbox" checked={onlyFast} onChange={(e) => setOnlyFast(e.target.checked)} /> Only those with a
            fast version ({fastCount})
          </label>
        )}
        {unusedCount > 0 && (
          <label>
            <input type="checkbox" checked={hideUnused} onChange={(e) => setHideUnused(e.target.checked)} /> Hide the{' '}
            {unusedCount} the game never uses
          </label>
        )}
      </div>

      {timing(due, due.some((entry) => timeOf(entry)))}

      <p className="legend">
        <span>
          {shown.length} of {entries.length} animations
        </span>
        {isMoves && (
          <>
            <span>
              <i className="visual" /> Visuals
            </span>
            <span>
              <i className="sound" /> Waiting for sound
            </span>
          </>
        )}
      </p>

      {[...groups].map(([heading, members]) => (
        <div key={heading} className="group">
          {heading && <h3>{heading}</h3>}
          <ul>{members.map(row)}</ul>
        </div>
      ))}
      {shown.length === 0 && entries.length > 0 && <p>Nothing matches{search && ` “${search}”`}.</p>}
    </section>
  );
}
