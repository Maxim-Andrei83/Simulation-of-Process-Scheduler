import { STATE_COLOR, STATE_ABBR, STATE_TEXTCOLOR } from "../lib/model.js";

// Renders one process as a column: a state band (left, colW wide) and a thin
export default function ProcessColumn({ proc, layout, animTime, yf, onHover, onLeave }) 
{
  const { colW, memW, memGap, padTop, plotH, colX } = layout;
  const memX = colX + colW + memGap;

  const stateRects = [];
  proc.stateIv.forEach((iv, i) => {
    const visEnd = Math.min(iv.end, animTime);
    if (visEnd <= iv.start) return;
    const y = yf(iv.start);
    const h = Math.max(1, yf(visEnd) - yf(iv.start));
    const textColor = STATE_TEXTCOLOR[iv.state] || "#fff";

    stateRects.push(
      <g key={`s${i}`}>
        <rect
          className="barseg"
          x={colX}
          y={y}
          width={colW}
          height={h}
          rx={2}
          fill={STATE_COLOR[iv.state] || "#444"}
          onMouseMove={(e) =>
            onHover({
              pid: proc.pid,
              state: iv.state,
              cpu: iv.cpu,
              start: iv.start,
              end: iv.end,
              x: e.clientX + 14,
              y: e.clientY + 14,
            })
          }
          onMouseLeave={onLeave}
        />
        {h > 14 && (
          <text className="seg-label" x={colX + 8} y={y + 13} fill={textColor}>
            {STATE_ABBR[iv.state] || iv.state}
          </text>
        )}
        {iv.state === "RUNNING" && iv.cpu >= 0 && h >= 9 && (
          <>
            <circle cx={colX + colW - 12} cy={y + 11} r={7} fill="#0d1117" stroke="#0d1117" />
            <text
              x={colX + colW - 12}
              y={y + 11 + 3.2}
              textAnchor="middle"
              fontFamily="var(--mono)"
              fontSize="9.5"
              fontWeight="700"
              fill="#ffffff"
            >
              {iv.cpu}
            </text>
          </>
        )}
      </g>
    );
  });

  const memRects = [];
  proc.memIv.forEach((iv, i) => {
    const visEnd = Math.min(iv.end, animTime);
    if (visEnd <= iv.start) return;
    const y = yf(iv.start);
    const h = Math.max(1, yf(visEnd) - yf(iv.start));
    memRects.push(
      <rect
        key={`m${i}`}
        x={memX}
        y={y}
        width={memW}
        height={h}
        rx={1}
        fill={iv.inRAM ? "var(--ram)" : "var(--disk)"}
      />
    );
  });

  return (
    <g>
      <rect className="col-bg" x={colX} y={padTop} width={colW} height={plotH} rx={3} />
      <rect className="col-bg" x={memX} y={padTop} width={memW} height={plotH} rx={2} />
      {stateRects}
      {memRects}
    </g>
  );
}
