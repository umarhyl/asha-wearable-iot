import { promises as fs } from "node:fs";
import path from "node:path";
import type { SessionPayload, StoredSession, TriggerType } from "@/types/asha";

const DEFAULT_STORE_PATH = path.join(process.cwd(), "data", "sessions.json");
const VALID_TRIGGERS = new Set<TriggerType>(["AUTO", "MANUAL", "REMOTE"]);

function isFiniteNum(value: unknown): value is number {
  return typeof value === "number" && Number.isFinite(value);
}

export function validateSessionPayload(raw: unknown): SessionPayload | null {
  if (!raw || typeof raw !== "object") return null;
  const r = raw as Record<string, unknown>;

  if (typeof r.device_id !== "string" || r.device_id.trim().length === 0 || r.device_id.length > 64) {
    return null;
  }
  if (typeof r.session_id !== "string" || r.session_id.trim().length === 0 || r.session_id.length > 64) {
    return null;
  }
  const trigger = typeof r.trigger_type === "string" ? (r.trigger_type as TriggerType) : null;
  if (!trigger || !VALID_TRIGGERS.has(trigger)) return null;

  if (
    !isFiniteNum(r.duration_sec) ||
    r.duration_sec <= 0 ||
    !isFiniteNum(r.bpm_before) ||
    !isFiniteNum(r.bpm_after) ||
    !isFiniteNum(r.rmssd_before) ||
    !isFiniteNum(r.rmssd_after)
  ) {
    return null;
  }

  const deltaBpm = isFiniteNum(r.recovery_delta_bpm)
    ? r.recovery_delta_bpm
    : Math.round((r.bpm_after - r.bpm_before) * 10) / 10;
  const deltaRmssd = isFiniteNum(r.recovery_delta_rmssd)
    ? r.recovery_delta_rmssd
    : Math.round((r.rmssd_after - r.rmssd_before) * 10) / 10;

  return {
    device_id: r.device_id.trim(),
    session_id: r.session_id.trim(),
    trigger_type: trigger,
    duration_sec: Math.round(r.duration_sec),
    bpm_before: Math.round(r.bpm_before * 10) / 10,
    bpm_after: Math.round(r.bpm_after * 10) / 10,
    rmssd_before: Math.round(r.rmssd_before * 10) / 10,
    rmssd_after: Math.round(r.rmssd_after * 10) / 10,
    recovery_delta_bpm: Math.round(deltaBpm * 10) / 10,
    recovery_delta_rmssd: Math.round(deltaRmssd * 10) / 10,
  };
}

export async function readSessions(storePath = DEFAULT_STORE_PATH): Promise<StoredSession[]> {
  try {
    const raw = await fs.readFile(storePath, "utf8");
    const parsed = JSON.parse(raw);
    return Array.isArray(parsed) ? (parsed as StoredSession[]) : [];
  } catch (err) {
    if ((err as NodeJS.ErrnoException).code === "ENOENT") return [];
    throw err;
  }
}

export async function saveSession(
  payload: SessionPayload,
  storePath = DEFAULT_STORE_PATH,
): Promise<{ session: StoredSession; duplicate: boolean }> {
  const existing = await readSessions(storePath);
  const found = existing.find(
    (s) => s.device_id === payload.device_id && s.session_id === payload.session_id,
  );
  if (found) {
    return { session: found, duplicate: true };
  }

  const entry: StoredSession = {
    ...payload,
    recorded_at: new Date().toISOString(),
  };

  // Atomic write via temp-file rename (single-instance JSON store)
  const updated = [entry, ...existing].slice(0, 500);
  await fs.mkdir(path.dirname(storePath), { recursive: true });
  const tmpPath = `${storePath}.${process.pid}.${Date.now()}.tmp`;
  await fs.writeFile(tmpPath, JSON.stringify(updated, null, 2), "utf8");
  await fs.rename(tmpPath, storePath);

  return { session: entry, duplicate: false };
}
