// Switches which completed run (LRU / SIEVE) the timeline shows. The manual
// file loaders are a fallback for the demo: if the API server fails to start
function readJSON(file, cb) 
{
  const fr = new FileReader();
  fr.onload = () => {
    try 
    {
        cb(JSON.parse(fr.result));
    } 
    catch 
    {
        alert("Not valid JSON: " + file.name);
    }
  };
  fr.readAsText(file);
}

export default function Controls({ activeRun, setActiveRun, setSim, addStats }) 
{
  return (
    <div className="controls">
      <div className={`seg${activeRun === "sieve" ? " amber" : ""}`}>
        <button aria-pressed={activeRun === "lru"} onClick={() => setActiveRun("lru")}>
          LRU
        </button>
        <button aria-pressed={activeRun === "sieve"} onClick={() => setActiveRun("sieve")}>
          SIEVE
        </button>
      </div>

      <details className="fallback">
        <summary>load files manually</summary>
        <div className="loadrow">
          <label className="filebtn">
            sim LRU
            <input type="file" accept=".json"
              onChange={(e) => e.target.files[0] && readJSON(e.target.files[0], (d) => setSim("lru", d))} />
          </label>
          <label className="filebtn">
            sim SIEVE
            <input type="file" accept=".json"
              onChange={(e) => e.target.files[0] && readJSON(e.target.files[0], (d) => setSim("sieve", d))} />
          </label>
          <label className="filebtn">
            stats
            <input type="file" accept=".json" multiple
              onChange={(e) => [...e.target.files].forEach((f) => readJSON(f, addStats))} />
          </label>
        </div>
      </details>
    </div>
  );
}
