// Static key for the state colors, CPU badge, and memory band.
const STATES = [
  ["running", "var(--running)"],
  ["ready", "var(--ready)"],
  ["syscall", "var(--syscall)"],
  ["suspended", "var(--suspended)"],
  ["loading", "var(--loading)"],
  ["terminated", "var(--terminated)"],
];

export default function Legend() {
  return (
    <div className="legend">
      {STATES.map(([name, color]) => (
        <span key={name}>
          <i className="sw" style={{ background: color }} />
          {name}
        </span>
      ))}
      <span style={{ marginLeft: 10 }}>
        <i className="cpucircle">0</i>cpu
      </span>
      <span style={{ marginLeft: 10 }}>
        <i className="sw" style={{ background: "var(--ram)" }} />
        RAM
      </span>
      <span>
        <i className="sw" style={{ background: "var(--disk)" }} />
        disk
      </span>
    </div>
  );
}
