import { useState } from "react";

// Default process list shown in the textarea — the user edits or replaces it.
const DEFAULT_PROCESSES = `process
release 0
memory 256
priority 3
sequence (8 4 6 5 10)

process
release 0
memory 256
priority 2
sequence (12 6 8)

process
release 4
memory 384
priority 1
sequence (6 4 6 4 6)`;

const DEFAULT_PARAMS = {
  processors: 4,
  memory: 1536,
  sysPeriod: 200,
  diskRate: 50,
  quantum: 3,
  algorithm: "RR",
  minResidency: 0,
  minRunTime: 0,
  agingDelta: 1,
  agingInterval: 1,
  eagerEviction: false,
};

const ALGORITHMS = ["RR", "FCFS", "SRTF", "PP", "PP_AGING"];

const NUM_FIELDS = [
  ["processors", "processors", 1],
  ["memory", "memory (RAM)", 1],
  ["sysPeriod", "sys_period", 0],
  ["diskRate", "disk_rate", 0],
  ["quantum", "quantum", 0],
  ["minResidency", "min_residency", 0],
  ["minRunTime", "min_run_time", 0],
  ["agingDelta", "aging_delta", 1],
  ["agingInterval", "aging_interval", 1],
];

export default function RunPanel({ onRun, running, error }) 
{
  const [params, setParams] = useState(DEFAULT_PARAMS);
  const [processesText, setProcessesText] = useState(DEFAULT_PROCESSES);

  const setField = (k, v) => setParams((p) => ({ ...p, [k]: v }));

  return (
    <div className="runpanel">
      <div className="paramgrid">
        {NUM_FIELDS.map(([key, label, min]) => (
          <label key={key} className="field">
            <span>{label}</span>
            <input
              type="number"
              value={params[key]}
              min={min}
              onChange={(e) => setField(key, e.target.value === "" ? "" : +e.target.value)}
            />
          </label>
        ))}
        <label className="field">
          <span>algorithm</span>
          <select value={params.algorithm} onChange={(e) => setField("algorithm", e.target.value)}>
            {ALGORITHMS.map((a) => (
              <option key={a} value={a}>
                {a}
              </option>
            ))}
          </select>
        </label>
        <label className="field checkbox">
          <span>eager_eviction</span>
          <input
            type="checkbox"
            checked={params.eagerEviction}
            onChange={(e) => setField("eagerEviction", e.target.checked)}
          />
        </label>
      </div>

      <label className="field tall">
        <span>processes</span>
        <textarea
          value={processesText}
          spellCheck={false}
          onChange={(e) => setProcessesText(e.target.value)}
          rows={10}
        />
      </label>

      <div className="runbar">
        <button className="runbtn" disabled={running} onClick={() => onRun(params, processesText)}>
          {running ? "running both policies\u2026" : "\u25b6 run simulation (LRU + SIEVE)"}
        </button>
        {error && <span className="runerr">{error}</span>}
      </div>
    </div>
  );
}
