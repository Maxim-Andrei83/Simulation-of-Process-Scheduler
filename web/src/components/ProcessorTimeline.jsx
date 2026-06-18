import { useState, useRef, useEffect, useMemo, useCallback } from "react";
import { buildProcessorModel, niceTicks, colorForPid } from "../lib/model.js";
import Tooltip from "./Tooltip.jsx";

// Per-processor view: each column is a CPU; blocks show which process ran on it
const PAD_TOP = 6;
const PAD_BOTTOM = 20;
const AXIS_W = 44;
const HEAD_H = 30;
const COL_W = 200;
const COL_GAP = 24;
const CPU_BLOCK = COL_W + COL_GAP;

const SYS_COLOR = "#7d8a99"; // system process — neutral grey
const IDLE_FILL = "var(--grid)";

export default function ProcessorTimeline({ sim }) 
{
  const model = useMemo(() => buildProcessorModel(sim), [sim]);
  const maxTime = model ? model.total : 0;

  const [animTime, setAnimTime] = useState(0);
  const [playing, setPlaying] = useState(false);
  const [pxPerUnit, setPxPerUnit] = useState(null);
  const [tip, setTip] = useState(null);

  const matrixRef = useRef(null);
  const headRef = useRef(null);
  const axisRef = useRef(null);
  const bodyRef = useRef(null);
  const rafRef = useRef(null);

  useEffect(() => {
    if (model && model.total > 0) {
      setAnimTime(0);
      setPlaying(true);
    }
  }, [sim]);

  const visibleH = () => (matrixRef.current ? matrixRef.current.clientHeight : 560) - HEAD_H;
  const fitPx = useCallback(() => {
    const vis = visibleH();
    return maxTime > 0 ? (vis - PAD_TOP - PAD_BOTTOM) / maxTime : 6;
  }, [maxTime]);

  useEffect(() => {
    if (!playing) 
      return;

    let last = performance.now();
    const tick = (now) => {
      const dt = (now - last) / 1000;
      last = now;
      setAnimTime((t) => {
        const nt = Math.min(maxTime, t + dt * (maxTime / 6));

        if (nt >= maxTime) 
          setPlaying(false);

        return nt;
      });
      if (playing) 
        rafRef.current = requestAnimationFrame(tick);
    };

    rafRef.current = requestAnimationFrame(tick);
    return () => rafRef.current && cancelAnimationFrame(rafRef.current);
  }, [playing, maxTime]);

  const togglePlay = () => {
    if (!playing && animTime >= maxTime) 
      setAnimTime(0);
    setPlaying((p) => !p);
  };

  const onBodyScroll = () => {
    const b = bodyRef.current;
    if (headRef.current && headRef.current.firstChild)
      headRef.current.firstChild.style.transform = `translateX(${-b.scrollLeft}px)`;
    if (axisRef.current && axisRef.current.firstChild)
      axisRef.current.firstChild.style.transform = `translateY(${-b.scrollTop}px)`;
  };

  if (!model || !model.cpus.length) {
    return (
      <div className="panel">
        <div className="empty">No processor trace for this run.</div>
      </div>
    );
  }

  const nCpu = model.cpus.length;
  const bodyW = nCpu * CPU_BLOCK;
  const effPx = pxPerUnit === null ? fitPx() : pxPerUnit;
  const plotH = maxTime * effPx;
  const H = PAD_TOP + plotH + PAD_BOTTOM;
  const yf = (t) => PAD_TOP + t * effPx;
  const ticks = niceTicks(maxTime, Math.max(4, Math.round(plotH / 60)));

  const blockFill = (b) =>
    b.state === "USER" ? colorForPid(b.pid) : b.state === "SYS" ? SYS_COLOR : IDLE_FILL;
  const blockLabel = (b) =>
    b.state === "USER" ? "P" + b.pid : b.state === "SYS" ? "SYS" : "";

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
            {model.cpus.map((c, ci) => (
              <text
                key={c.cid}
                className="pname-svg"
                x={ci * CPU_BLOCK + COL_W / 2}
                y={HEAD_H / 2 + 4}
                textAnchor="middle"
              >
                CPU {c.cid}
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
            {model.cpus.map((c, ci) => {
              const x = ci * CPU_BLOCK;
              return (
                <g key={c.cid}>
                  <rect className="col-bg" x={x} y={PAD_TOP} width={COL_W} height={plotH} rx={3} />
                  {c.iv.map((b, i) => {
                    const visEnd = Math.min(b.end, animTime);
                    if (visEnd <= b.start) 
                      return null;
                    
                    const y = yf(b.start);
                    const h = Math.max(1, yf(visEnd) - yf(b.start));
                    if (b.state === "IDLE") return null; // leave idle as background
                    return (
                      <g key={i}>
                        <rect
                          className="barseg"
                          x={x}
                          y={y}
                          width={COL_W}
                          height={h}
                          rx={2}
                          fill={blockFill(b)}
                          onMouseMove={(e) =>
                            setTip({
                              pid: b.state === "USER" ? b.pid : b.state,
                              state: b.state === "SYS" ? "system process" : "running",
                              cpu: c.cid,
                              start: b.start,
                              end: b.end,
                              x: e.clientX + 14,
                              y: e.clientY + 14,
                            })
                          }
                          onMouseLeave={() => setTip(null)}
                        />
                        {h > 14 && (
                          <text className="seg-label" x={x + 8} y={y + 14} fill="#06231a">
                            {blockLabel(b)}
                          </text>
                        )}
                      </g>
                    );
                  })}
                </g>
              );
            })}
            <line className="cursor" x1={0} y1={yf(animTime)} x2={bodyW} y2={yf(animTime)} />
          </svg>
        </div>
      </div>

      <div className="legend">
        <span>
          <i className="sw" style={{ background: SYS_COLOR }} />
          system process
        </span>
        <span>
          <i className="sw" style={{ background: "var(--grid)" }} />
          idle
        </span>
        <span style={{ color: "var(--dim)" }}>each process has its own color</span>
      </div>

      <Tooltip data={tip} />
    </div>
  );
}
