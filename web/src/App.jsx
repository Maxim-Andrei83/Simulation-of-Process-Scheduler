import { useState } from "react";
import { useSimulationData } from "./lib/useSimulationData.js";
import RunPanel from "./components/RunPanel.jsx";
import Controls from "./components/Controls.jsx";
import Timeline from "./components/Timeline.jsx";
import ProcessorTimeline from "./components/ProcessorTimeline.jsx";
import AlgorithmTable from "./components/AlgorithmTable.jsx";

export default function App() 
{
  const { runs, running, error, runSimulation, setSim, addStats, accumulated, resetAccumulated } =
    useSimulationData();
  const [activeRun, setActiveRun] = useState("lru");
  const [view, setView] = useState("processors"); // "processors" or "processes"

  const sim = runs[activeRun].sim;

  return (
    <div className="wrap">
      <header>
        <p className="eyebrow">process scheduler &middot; trace instrument</p>
        <h1>
          Scheduler timeline<span className="blink">_</span>
        </h1>
      </header>

      <section>
        <p className="label">simulation input</p>
        <RunPanel onRun={runSimulation} running={running} error={error} />
      </section>

      <Controls
        activeRun={activeRun}
        setActiveRun={setActiveRun}
        setSim={setSim}
        addStats={addStats}
      />

      <section>
        <div className="viewbar">
          <p className="label" style={{ margin: 0, flex: 1 }}>
            {view === "processors" ? "per-processor timeline" : "per-process timeline"} &middot;{" "}
            {activeRun.toUpperCase()}
          </p>
          <div className="seg">
            <button aria-pressed={view === "processors"} onClick={() => setView("processors")}>
              processors
            </button>
            <button aria-pressed={view === "processes"} onClick={() => setView("processes")}>
              processes
            </button>
          </div>
        </div>
        {view === "processors" ? (
          <ProcessorTimeline sim={sim} />
        ) : (
          <Timeline sim={sim} amber={activeRun === "sieve"} />
        )}
      </section>

      <section>
        <p className="label">algorithm comparison &middot; same input</p>
        <AlgorithmTable accumulated={accumulated} onReset={resetAccumulated} />
      </section>
    </div>
  );
}
