// Cross-algorithm comparison table. Fills in real time as you run each
// algorithm (same input).

// [key, label, lower-is-better?]
const METRICS = [
  ["avgWaiting", "avg wait", true],
  ["avgTurnaround", "turnaround", true],
  ["avgResponse", "response", true],
  ["cpuUtilization", "cpu %", false],
  ["throughput", "thrpt", false],
  ["contextSwitches", "ctx sw", true],
  ["residencyRatio", "residency %", false],
  ["policyEvictions", "evict", true],
  ["swapIns", "swaps", true],
];

function fmt(v) {
  if (v == null || Number.isNaN(v)) return "\u2014";
  return Math.abs(v) >= 100 || Number.isInteger(v) ? Math.round(v).toString() : v.toFixed(2);
}

export default function AlgorithmTable({ accumulated, onReset }) 
{
  if (!accumulated || accumulated.length === 0) {
    return (
      <div className="panel algotable-empty">
        Run an algorithm to start the comparison. Each algorithm you run (on the same input)
        is added here; re-running one updates its row, and changing the input resets the table.
      </div>
    );
  }

  // flatten to rows {algorithm, policy, stats} for best-value detection
  const rows = [];
  for (const e of accumulated) 
  {
    if (e.lru) rows.push({ algorithm: e.algorithm, policy: "LRU", stats: e.lru });
    if (e.sieve) rows.push({ algorithm: e.algorithm, policy: "SIEVE", stats: e.sieve });
  }

  // best value per metric across all rows
  const best = {};
  for (const [key, , lower] of METRICS) 
  {
    let b = null;
    for (const r of rows) {
      const v = r.stats?.[key];
      if (v == null || Number.isNaN(v)) continue;
      if (b == null || (lower ? v < b : v > b)) b = v;
    }
    best[key] = b;
  }

  return (
    <div className="panel">
      <div className="algotable-bar">
        <span className="algotable-hint">
          {accumulated.length} algorithm{accumulated.length > 1 ? "s" : ""} &middot; best value per column highlighted
        </span>
        <button className="algotable-reset" onClick={onReset}>
          clear
        </button>
      </div>
      <div className="algotable-scroll">
        <table className="algotable">
          <thead>
            <tr>
              <th className="c-algo">algorithm</th>
              <th className="c-pol">policy</th>
              {METRICS.map(([key, label]) => (
                <th key={key}>{label}</th>
              ))}
            </tr>
          </thead>
          <tbody>
            {accumulated.map((e) => {
              const sub = [];
              if (e.lru) sub.push(["LRU", e.lru]);
              if (e.sieve) sub.push(["SIEVE", e.sieve]);
              return sub.map(([pol, stats], i) => (
                <tr key={e.algorithm + pol} className={i === 0 ? "grp-top" : ""}>
                  {i === 0 && (
                    <td className="c-algo" rowSpan={sub.length}>
                      {e.algorithm}
                    </td>
                  )}
                  <td className="c-pol">{pol}</td>
                  {METRICS.map(([key]) => {
                    const v = stats?.[key];
                    const isBest = v != null && best[key] != null && v === best[key];
                    return (
                      <td key={key} className={isBest ? "best" : ""}>
                        {fmt(v)}
                      </td>
                    );
                  })}
                </tr>
              ));
            })}
          </tbody>
        </table>
      </div>

      <div className="algobars">
        <BarGroup title="avg waiting" metric="avgWaiting" accumulated={accumulated} />
        <BarGroup title="avg turnaround" metric="avgTurnaround" accumulated={accumulated} />
      </div>
    </div>
  );
}

// Two bars per algorithm — LRU and SIEVE — each labeled, so the chart is fully
function BarGroup({ title, metric, accumulated }) 
{
  const rows = [];
  for (const e of accumulated) {
    if (e.lru?.[metric] != null) rows.push({ label: e.algorithm, policy: "LRU", value: e.lru[metric] });
    if (e.sieve?.[metric] != null) rows.push({ label: e.algorithm, policy: "SIEVE", value: e.sieve[metric] });
  }
  if (rows.length === 0) return null;

  const max = Math.max(...rows.map((d) => d.value), 1);
  const min = Math.min(...rows.map((d) => d.value));

  return (
    <div className="bargroup">
      <p className="bargroup-title">{title}</p>
      <div className="barlegend">
        <span><i className="sw lru" />LRU</span>
        <span><i className="sw sieve" />SIEVE</span>
      </div>
      {rows.map((d, i) => (
        <div className="barrow" key={d.label + d.policy}>
          <span className="barlabel">
            {d.label} <em>{d.policy}</em>
          </span>
          <span className="bartrack">
            <span
              className={"barfill " + d.policy.toLowerCase()}
              style={{ width: `${(d.value / max) * 100}%` }}
            />
          </span>
          <span className={"barval" + (d.value === min ? " best" : "")}>
            {d.value >= 100 ? Math.round(d.value) : d.value.toFixed(1)}
          </span>
        </div>
      ))}
    </div>
  );
}
