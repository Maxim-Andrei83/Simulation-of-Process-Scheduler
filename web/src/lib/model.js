// Data model: transforms the simulator's raw per-event snapshots into
// per-process interval bands ready for rendering. 

export const STATE_COLOR = {
  RUNNING: "var(--running)",
  READY: "var(--ready)",
  SYSCALL: "var(--syscall)",
  SUSPENDED: "var(--suspended)",
  LOADING: "var(--loading)",
  TERMINATED: "var(--terminated)",
  UNKNOWN: "#444",
};

export const STATE_ABBR = {
  RUNNING: "RUN",
  READY: "READY",
  SYSCALL: "SYSCALL",
  SUSPENDED: "SUSP",
  LOADING: "LOAD",
  TERMINATED: "TERM",
  UNKNOWN: "?",
};

export const STATE_TEXTCOLOR = {
  RUNNING: "#06231a",
  READY: "#eaf1ff",
  SYSCALL: "#f7f2ff",
  SUSPENDED: "#241704",
  LOADING: "#241003",
  TERMINATED: "#5b6b7d",
  UNKNOWN: "#fff",
};

// Merge consecutive intervals that are equal (per `eq`) and contiguous.
function coalesce(intervals, eq) 
{
  if (!intervals.length) 
    return intervals;

  const out = [{ ...intervals[0] }];

  for (let i = 1; i < intervals.length; i++) 
  {
    const last = out[out.length - 1];
    if (eq(last, intervals[i]) && last.end === intervals[i].start) 
    {
        last.end = intervals[i].end;
    } 
    else 
    {
        out.push({ ...intervals[i] });
    }
  }
  return out;
}

// Build the render model from a loaded simulation JSON.
// Returns { total, procs: [{ pid, stateIv, memIv }] } or null.
export function buildModel(sim) 
{
  if (!sim || !sim.snapshots) 
    return null;

  // Determine the real end of activity. A trailing all-TERMINATED tail
  // (e.g. a far-future system-release event) must not stretch the axis.
  let lastActive = 0;
  for (const s of sim.snapshots) 
  {
    if (s.state !== "TERMINATED" && s.time > lastActive) 
        lastActive = s.time;
  }
  const declared = sim.totalTime || Math.max(...sim.snapshots.map((s) => s.time), 0);
  const lastTime = Math.max(...sim.snapshots.map((s) => s.time), 0);

  let total;
  if (lastActive > 0 && declared > lastActive * 2) 
  {
      total = lastActive + Math.max(1, Math.round(lastActive * 0.04));
  } 
  else 
  {
      total = Math.min(declared, lastTime);
  }

  // group snapshots by process
  const byPid = {};
  for (const s of sim.snapshots) 
  {
      (byPid[s.processId] = byPid[s.processId] || []).push(s);
  }

  const procs = [];
  for (const pid of Object.keys(byPid).map(Number).sort((a, b) => a - b)) // sort processes by pid
  {
    const arr = byPid[pid].slice().sort((a, b) => a.time - b.time); // sort a copy of snapshots for each process by time

    // collapse to one settled snapshot per distinct time (keep the last)
    const settled = [];
    for (const s of arr) 
    {
      if (settled.length && settled[settled.length - 1].time === s.time) 
      {
          settled[settled.length - 1] = s;
      } 
      else 
      {
          settled.push(s);
      }
    }

    const stateIv = [];
    const memIv = [];
    for (let i = 0; i < settled.length; i++) 
    {
        const s = settled[i];
        if (s.time >= total) 
            continue;
        
        const next = i + 1 < settled.length ? settled[i + 1].time : total;
        const end = Math.min(next, total);

        if (end <= s.time) 
          continue;

        stateIv.push({ start: s.time, end, state: s.state, cpu: s.processorId });
        memIv.push({ start: s.time, end, inRAM: s.inRAM });
    }

    procs.push({
      pid,
      stateIv: coalesce(stateIv, (a, b) => a.state === b.state && a.cpu === b.cpu),
      memIv: coalesce(memIv, (a, b) => a.inRAM === b.inRAM),
    });
  }

  return { total, procs };
}

// Build the per-PROCESSOR model: for each CPU, the intervals of what ran on it.
export function buildProcessorModel(sim) 
{
  if (!sim || !sim.processorSnapshots) 
      return null;

  const snaps = sim.processorSnapshots;

  let lastActive = 0;
  for (const s of snaps) 
  {
      if (s.state !== "IDLE" && s.time > lastActive) 
          lastActive = s.time;
  }

  const declared = sim.totalTime || Math.max(...snaps.map((s) => s.time), 0);
  const lastTime = Math.max(...snaps.map((s) => s.time), 0);

  let total;
  if (lastActive > 0 && declared > lastActive * 2) 
  {
      total = lastActive + Math.max(1, Math.round(lastActive * 0.04));
  } 
  else 
  {
      total = Math.min(declared, lastTime);
  }

  // group by processor id
  const byCpu = {};
  for (const s of snaps) 
  {
      (byCpu[s.processorId] = byCpu[s.processorId] || []).push(s);
  }

  const cpus = [];
  for (const cid of Object.keys(byCpu).map(Number).sort((a, b) => a - b)) 
  {
    const arr = byCpu[cid].slice().sort((a, b) => a.time - b.time);

    // keep one settled snapshot per distinct time
    const settled = [];
    for (const s of arr) 
    {
      if (settled.length && settled[settled.length - 1].time === s.time) 
      {
          settled[settled.length - 1] = s;
      } 
      else 
      {
          settled.push(s);
      }
    }

    const iv = [];
    for (let i = 0; i < settled.length; i++) 
    {
      const s = settled[i];
      if (s.time >= total) 
          continue;

      const next = i + 1 < settled.length ? settled[i + 1].time : total;
      const end = Math.min(next, total);

      if (end <= s.time) 
          continue;

      iv.push({ start: s.time, end, state: s.state, pid: s.processId });
    }

    cpus.push({
      cid,
      iv: coalesce(iv, (a, b) => a.state === b.state && a.pid === b.pid),
    });
  }

  return { total, cpus };
}

// Stable color for a process id, so the same process keeps its color across
const PROC_PALETTE = [
  "#3dd9a0", "#4a7fe0", "#8b3fd9", "#e0a93c", "#d4711f",
  "#e0566a", "#3db4d9", "#9ad43d", "#d93da0", "#6a5ae0",
];
export function colorForPid(pid) 
{
  return PROC_PALETTE[pid % PROC_PALETTE.length];
}

// "Nice" axis tick values for a 0..max range.
export function niceTicks(max, count) 
{
  if (max <= 0) 
    return [0];

  const raw = max / count;
  const mag = Math.pow(10, Math.floor(Math.log10(raw)));
  const norm = raw / mag;
  const step = (norm < 1.5 ? 1 : norm < 3 ? 2 : norm < 7 ? 5 : 10) * mag;
  const out = [];
  for (let t = 0; t <= max + 1e-6; t += step) 
      out.push(Math.round(t));
  return out;
}
