import test from "node:test";
import assert from "node:assert/strict";
import os from "node:os";
import path from "node:path";
import { promises as fs } from "node:fs";
import { readSessions, saveSession, validateSessionPayload } from "./storage.ts";
import { sessionsToCsv } from "./csv.ts";

test("validateSessionPayload rejects invalid input and computes missing deltas", () => {
  assert.equal(validateSessionPayload(null), null);
  assert.equal(validateSessionPayload({ device_id: "" }), null);
  assert.equal(
    validateSessionPayload({
      device_id: "asha-01",
      session_id: "s1",
      trigger_type: "UNKNOWN",
      duration_sec: 90,
      bpm_before: 98,
      bpm_after: 80,
      rmssd_before: 22,
      rmssd_after: 38,
    }),
    null,
  );

  const valid = validateSessionPayload({
    device_id: "asha-01",
    session_id: "sess-001",
    trigger_type: "AUTO",
    duration_sec: 90,
    bpm_before: 98.2,
    bpm_after: 79.5,
    rmssd_before: 22.4,
    rmssd_after: 38.1,
  });

  assert.ok(valid);
  assert.equal(valid.recovery_delta_bpm, -18.7);
  assert.equal(valid.recovery_delta_rmssd, 15.7);
});

test("saveSession persists atomically, deduplicates session_id, and exports safe CSV", async () => {
  const tmpDir = await fs.mkdtemp(path.join(os.tmpdir(), "asha-store-"));
  const storePath = path.join(tmpDir, "sessions.json");

  try {
    assert.deepEqual(await readSessions(storePath), []);

    const payload = validateSessionPayload({
      device_id: "=asha-01",
      session_id: "sess-101",
      trigger_type: "MANUAL",
      duration_sec: 60,
      bpm_before: 96.0,
      bpm_after: 81.0,
      rmssd_before: 24.0,
      rmssd_after: 37.5,
      recovery_delta_bpm: -15.0,
      recovery_delta_rmssd: 13.5,
    });
    assert.ok(payload);

    const first = await saveSession(payload, storePath);
    assert.equal(first.duplicate, false);

    const dup = await saveSession(payload, storePath);
    assert.equal(dup.duplicate, true);

    const list = await readSessions(storePath);
    assert.equal(list.length, 1);

    const csv = sessionsToCsv(list);
    assert.ok(csv.includes("'=asha-01"), "CSV should neutralize formula injection prefix");
    assert.ok(csv.includes("sess-101"));
  } finally {
    await fs.rm(tmpDir, { recursive: true, force: true });
  }
});
