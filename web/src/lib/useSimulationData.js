import { useState, useEffect, useCallback, useRef } from "react";

// Manages the two runs (LRU and SIEVE), each with a simulation trace and a
// stats record. Data arrives three ways:
//   1. runSimulation()  -> POST to the orchestration server, then re-fetch
//   2. auto-fetch on mount from /data (if files already exist)
//   3. manual file load (fallback when no server is running)
const TARGETS = [
  ["lru", "sim", "/data/simulation_lru.json"],
  ["lru", "stats", "/data/stats_lru.json"],
  ["sieve", "sim", "/data/simulation_sieve.json"],
  ["sieve", "stats", "/data/stats_sieve.json"],
];

async function fetchAll() 
{
  const next = { lru: { sim: null, stats: null }, sieve: { sim: null, stats: null } };
  let any = false;
  for (const [run, kind, url] of TARGETS) 
  {
    try 
    {
      // cache-bust so a fresh run isn't served a stale file
      const res = await fetch(`${url}?t=${Date.now()}`);
      if (res.ok) 
      {
        next[run][kind] = await res.json();
        any = true;
      }
    } 
    catch 
    {
      /* not present */
    }
  }
  return any ? next : null;
}

// Signature of the input EXCLUDING the algorithm: the algorithm is the thing we
// vary on purpose to compare, so changing only it should accumulate.
function inputSignature(params, processesText) 
{
    const { algorithm, ...rest } = params;
    return JSON.stringify(rest) + "\u241F" + (processesText || "").trim();
}

export function useSimulationData() 
{
  const [runs, setRuns] = useState({
    lru: { sim: null, stats: null },
    sieve: { sim: null, stats: null },
  });
  const [running, setRunning] = useState(false);
  const [error, setError] = useState(null);

  // Accumulated comparison across algorithms (same input). Keyed by algorithm
  // name; each holds { algorithm, lru: stats, sieve: stats }.
  const [accumulated, setAccumulated] = useState([]);
  const sigRef = useRef(null);

  useEffect(() => 
  {
    let cancelled = false;
    (async () => {
      const data = await fetchAll();
      if (!cancelled && data) setRuns(data);
    })();
    return () => {
      cancelled = true;
    };
  }, []);

  const runSimulation = useCallback(async (params, processesText) => {
    setRunning(true);
    setError(null);
    try 
    {
      const res = await fetch("/api/run", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ params, processesText }),
      });
      // read as text first; an empty or non-JSON body (e.g. server crashed
      // mid-run) would otherwise throw a confusing "Unexpected end of JSON input"
      const raw = await res.text();
      let body;
      try 
      {
        body = raw ? JSON.parse(raw) : {};
      } 
      catch 
      {
        throw new Error(
          `Server returned a non-JSON response (status ${res.status}). ` +
            `The run likely failed on the server side — check the server terminal. ` +
            `Response was: ${raw.slice(0, 200) || "(empty)"}`
        );
      }
      if (!res.ok || !body.ok) 
        throw new Error(body.error || `Run failed (status ${res.status}).`);
      
      const data = await fetchAll();
      if (data) 
      {
        setRuns(data);

        // accumulate this algorithm's result for the cross-algorithm table.
        const sig = inputSignature(params, processesText);
        const inputChanged = sigRef.current !== sig;
        sigRef.current = sig;
        const algo = params.algorithm;
        const entry = 
        {
          algorithm: algo,
          lru: data.lru?.stats || null,
          sieve: data.sieve?.stats || null,
        };
        setAccumulated((prev) => {
          const base = inputChanged ? [] : prev; // input changed - start fresh
          const idx = base.findIndex((e) => e.algorithm === algo);

          if (idx === -1) 
            return [...base, entry];

          const copy = base.slice(); // same algorithm re-run - overwrite its row
          copy[idx] = entry;
          return copy; 
        });
      }
    } 
    catch (e) 
    {
      const msg = String(e.message || e);
      setError(
        msg.includes("Failed to fetch")
          ? "Cannot reach the run server. Is `npm run server` running?"
          : msg
      );
    } 
    finally 
    {
      setRunning(false);
    }
  }, []);

  const setSim = useCallback((runKey, data) => {
    setRuns((prev) => ({ ...prev, [runKey]: { ...prev[runKey], sim: data } }));
  }, []);

  const addStats = useCallback((data) => {
    const key = (data.policy || "").toUpperCase().includes("SIEVE") ? "sieve" : "lru";
    setRuns((prev) => ({ ...prev, [key]: { ...prev[key], stats: data } }));
  }, []);

  const resetAccumulated = useCallback(() => setAccumulated([]), []);

  return { runs, running, error, runSimulation, setSim, addStats, accumulated, resetAccumulated };
}