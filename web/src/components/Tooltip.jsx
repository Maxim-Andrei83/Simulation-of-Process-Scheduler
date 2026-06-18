// Floating tooltip shown while hovering a state segment. Position and content
export default function Tooltip({ data }) 
{
  if (!data) return null;
  const { pid, state, cpu, start, end, x, y } = data;
  return (
    <div className="tip" style={{ left: x, top: y }}>
      <div className="tip-row">
        <span className="tip-k">process</span>
        <span>P{pid}</span>
      </div>
      <div className="tip-row">
        <span className="tip-k">state</span>
        <span>{state}</span>
      </div>
      {state === "RUNNING" && cpu >= 0 && (
        <div className="tip-row">
          <span className="tip-k">cpu</span>
          <span>{cpu}</span>
        </div>
      )}
      <div className="tip-row">
        <span className="tip-k">time</span>
        <span>
          {start} &rarr; {end}
        </span>
      </div>
    </div>
  );
}
