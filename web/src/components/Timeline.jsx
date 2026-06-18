import { useState, useRef, useEffect, useMemo, useCallback } from "react";
import { buildModel, niceTicks } from "../lib/model.js";
import ProcessColumn from "./ProcessColumn.jsx";
import Tooltip from "./Tooltip.jsx";
import Legend from "./Legend.jsx";

// Layout constants (px). Columns keep a fixed readable width; many processes
// simply extend the body horizontally and it scrolls.
const PAD_TOP = 6;
const PAD_BOTTOM = 20;
const AXIS_W = 44;
const HEAD_H = 30;
const COL_W = 120;
const MEM_W = 14;
const MEM_GAP = 4;
const COL_GAP = 16;
const PROC_BLOCK = COL_W + MEM_GAP + MEM_W + COL_GAP;

export default function Timeline({ sim, amber }) {
  const model = useMemo(() => buildModel(sim), [sim]);
  const maxTime = model ? model.total : 0;

  const [animTime, setAnimTime] = useState(0);
  const [playing, setPlaying] = useState(false);
  const [pxPerUnit, setPxPerUnit] = useState(null); // null = fit-to-height
  const [tip, setTip] = useState(null);

  const matrixRef = useRef(null);
  const headRef = useRef(null);
  const axisRef = useRef(null);
  const bodyRef = useRef(null);
  const rafRef = useRef(null);

  // when the displayed run changes (new Run, or LRU/SIEVE switch), play from the start
  useEffect(() => {
    if (model && model.total > 0) {
      setAnimTime(0);
      setPlaying(true);
    }
  }, [sim]);

  const visibleH = () => {
    const h = matrixRef.current ? matrixRef.current.clientHeight : 560;
    return h - HEAD_H;
  };
  const fitPx = useCallback(() => {
    const vis = visibleH();
    return maxTime > 0 ? (vis - PAD_TOP - PAD_BOTTOM) / maxTime : 6;
  }, [maxTime]);

  // playback loop: advance through the whole trace in ~6 seconds
  useEffect(() => {
    if (!playing) return;
    let last = performance.now();
    const tick = (now) => {
      const dt = (now - last) / 1000;
      last = now;
      setAnimTime((t) => {
        const nt = Math.min(maxTime, t + dt * (maxTime / 6));
        if (nt >= maxTime) setPlaying(false);
        return nt;
      });
      if (playing) rafRef.current = requestAnimationFrame(tick);
    };
    rafRef.current = requestAnimationFrame(tick);
    return () => rafRef.current && cancelAnimationFrame(rafRef.current);
  }, [playing, maxTime]);

  const togglePlay = () => {
    if (!playing && animTime >= maxTime) setAnimTime(0);
    setPlaying((p) => !p);
  };

  const onBodyScroll = () => {
    const b = bodyRef.current;
    if (headRef.current && headRef.current.firstChild)
      headRef.current.firstChild.style.transform = `translateX(${-b.scrollLeft}px)`;
    if (axisRef.current && axisRef.current.firstChild)
      axisRef.current.firstChild.style.transform = `translateY(${-b.scrollTop}px)`;
  };

  if (!model || !model.procs.length) {
    return (
      <div className="panel">
        <div className="empty">No trace for this run. Load its simulation JSON.</div>
      </div>
    );
  }

  const nProc = model.procs.length;
  const bodyW = nProc * PROC_BLOCK;
  const effPx = pxPerUnit === null ? fitPx() : pxPerUnit;
  const plotH = maxTime * effPx;
  const H = PAD_TOP + plotH + PAD_BOTTOM;
  const yf = (t) => PAD_TOP + t * effPx;
  const ticks = niceTicks(maxTime, Math.max(4, Math.round(plotH / 60)));

  const layoutFor = (ci) => ({
    colW: COL_W,
    memW: MEM_W,
    memGap: MEM_GAP,
    padTop: PAD_TOP,
    plotH,
    colX: ci * PROC_BLOCK,
  });

  return (
    <div className="panel">
      <div className="player">
        <button className="play" onClick={togglePlay} aria-label="play/pause">
          {playing ? "\u275a\u275a" : "\u25b6"}
        </button>
        <input
          type="range"
          min={0}
          max={maxTime}
          value={animTime}
          onChange={(e) => {
            setPlaying(false);
            setAnimTime(+e.target.value);
          }}
        />
        <span className="clock">t = {Math.round(animTime)}</span>
        <span className="zoombar">
          <button title="shorter" onClick={() => setPxPerUnit((p) => (p === null ? fitPx() : p) / 1.6)}>
            &minus;
          </button>
          <button title="taller" onClick={() => setPxPerUnit((p) => (p === null ? fitPx() : p) * 1.6)}>
            +
          </button>
          <button className="fit" title="fit height" onClick={() => setPxPerUnit(null)}>
            fit
          </button>
        </span>
      </div>

      <div className="matrix" ref={matrixRef} style={{ height: "min(70vh, 760px)" }}>
        <div className="matrix-corner" />

        <div className="matrix-head" ref={headRef}>
          <svg width={bodyW} height={HEAD_H} viewBox={`0 0 ${bodyW} ${HEAD_H}`}>
            {model.procs.map((p, ci) => (
              <text
                key={p.pid}
                className="pname-svg"
                x={ci * PROC_BLOCK + COL_W / 2}
                y={HEAD_H / 2 + 4}
                textAnchor="middle"
              >
                P{p.pid}
              </text>
            ))}
          </svg>
        </div>

        <div className="matrix-axis" ref={axisRef}>
          <svg width={AXIS_W} height={H} viewBox={`0 0 ${AXIS_W} ${H}`}>
            {ticks.map((t) => (
              <text key={t} className="gtext" x={AXIS_W - 6} y={yf(t) + 3} textAnchor="end">
                {t}
              </text>
            ))}
          </svg>
        </div>

        <div className="matrix-body" ref={bodyRef} onScroll={onBodyScroll}>
          <svg width={bodyW} height={H} viewBox={`0 0 ${bodyW} ${H}`}>
            {ticks.map((t) => (
              <line key={t} className="gtick" x1={0} y1={yf(t)} x2={bodyW} y2={yf(t)} />
            ))}
            {model.procs.map((p, ci) => (
              <ProcessColumn
                key={p.pid}
                proc={p}
                layout={layoutFor(ci)}
                animTime={animTime}
                yf={yf}
                onHover={setTip}
                onLeave={() => setTip(null)}
              />
            ))}
            <line className="cursor" x1={0} y1={yf(animTime)} x2={bodyW} y2={yf(animTime)} />
          </svg>
        </div>
      </div>

      <Legend />
      <Tooltip data={tip} />
    </div>
  );
}
