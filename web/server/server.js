// Local orchestration server for the scheduler simulator.
//
// Responsibility: receive a run request from the web page, assemble an input
// file from the submitted parameters + process list, run scheduler.exe twice
// (once per replacement policy), and copy the produced JSON into the web app's
// public/data folder so the page can fetch it. The simulator itself stays
// unaware of the web app — this server is the only thing that knows about both.
//
// Run with:  npm run server   (from the web/ folder)

import express from "express";
import cors from "cors";
import { execFile } from "node:child_process";
import { promisify } from "node:util";
import { writeFile, copyFile, mkdir } from "node:fs/promises";
import { existsSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const run = promisify(execFile);
const __dirname = path.dirname(fileURLToPath(import.meta.url));

// --- paths, relative to this file (web/server/server.js) ---
const PROJECT_ROOT = path.resolve(__dirname, "..", ".."); // scheduler-simulator/
const BUILD_DIR = path.join(PROJECT_ROOT, "build");
const INPUT_DIR = path.join(PROJECT_ROOT, "input");
const OUTPUT_DIR = path.join(PROJECT_ROOT, "output");
const DATA_DIR = path.join(__dirname, "..", "public", "data"); // web/public/data
const EXE = path.join(BUILD_DIR, process.platform === "win32" ? "scheduler.exe" : "scheduler");

const PORT = 5174;
const POLICIES = ["lru", "sieve"]; // run order; matches the page's two runs

const app = express();
app.use(cors());
app.use(express.json({ limit: "1mb" }));

// Build the full input-file text from the form params and the process block text.
// The only line that differs between the two runs is `memory_policy`.
function buildInput(params, processesText, policyUpper) 
{
  const header = [
    `processors ${params.processors}`,
    `memory ${params.memory}`,
    `sys_period ${params.sysPeriod}`,
    `disk_rate ${params.diskRate}`,
    `quantum ${params.quantum}`,
    `algorithm ${params.algorithm}`,
    `min_residency ${params.minResidency}`,
    `min_run_time ${params.minRunTime}`,
    `aging_delta ${params.agingDelta}`,
    `aging_interval ${params.agingInterval}`,
    `eager_eviction ${params.eagerEviction ? 1 : 0}`,
    `memory_policy ${policyUpper}`,
    "",
  ].join("\n");
  return header + "\n" + processesText.trim() + "\n";
}

app.post("/api/run", async (req, res) => {
  const { params, processesText } = req.body || {};
  if (!params || !processesText) {
    return res.status(400).json({ ok: false, error: "Missing params or processesText." });
  }

  try {
    await mkdir(INPUT_DIR, { recursive: true });
    await mkdir(OUTPUT_DIR, { recursive: true });
    await mkdir(DATA_DIR, { recursive: true });

    for (const policy of POLICIES) 
    {
      const inputPath = path.join(INPUT_DIR, `generated_${policy}.txt`);
      const logPath = path.join(OUTPUT_DIR, `log_${policy}.txt`);
      await writeFile(inputPath, buildInput(params, processesText, policy.toUpperCase()), "utf8");

      // run the exe from the build dir so its ../output, ../input paths resolve
      let stdout = "", stderr = "";
      try 
      {
        const r = await run(EXE, [inputPath, logPath, policy], { cwd: BUILD_DIR });
        stdout = r.stdout || "";
        stderr = r.stderr || "";
      } 
      catch (e) 
      {
        throw new Error(
          `Simulator failed for ${policy}.\nexe: ${EXE}\n` +
            `args: ${inputPath} ${logPath} ${policy}\n` +
            `stdout: ${e.stdout || ""}\nstderr: ${e.stderr || e.message}`
        );
      }
      console.log(`[${policy}] exe stdout:\n${stdout}`);
      if (stderr) 
        console.log(`[${policy}] exe stderr:\n${stderr}`);

      // verify the two output files exist before copying, with a clear message
      const simSrc = path.join(OUTPUT_DIR, `simulation_${policy}.json`);
      const statSrc = path.join(OUTPUT_DIR, `stats_${policy}.json`);
      for (const f of [simSrc, statSrc]) 
      {
        if (!existsSync(f)) 
        {
          throw new Error(
            `Expected output not found: ${f}\n` +
              `The exe ran but didn't write this file. Most likely the exe wasn't ` +
              `rebuilt with the suffix change, so it still writes the old unsuffixed ` +
              `name. Check your output/ folder.\nexe stdout:\n${stdout}`
          );
        }
      }
      await copyFile(simSrc, path.join(DATA_DIR, `simulation_${policy}.json`));
      await copyFile(statSrc, path.join(DATA_DIR, `stats_${policy}.json`));
    }

    res.json({ ok: true });
  } 
  catch (err) 
  {
    console.error(err);
    res.status(500).json({ ok: false, error: String(err.stderr || err.message || err) });
  }
});

app.listen(PORT, () => {
  console.log(`scheduler orchestration server on http://localhost:${PORT}`);
  console.log(`exe: ${EXE}`);
});
