import type { StoredSession } from "@/types/asha";

function escapeCsvCell(value: string | number): string {
  let str = String(value);
  if (/^[=+\-@]/.test(str)) {
    str = `'${str}`;
  }
  if (/[",\r\n]/.test(str)) {
    return `"${str.replace(/"/g, '""')}"`;
  }
  return str;
}

export function sessionsToCsv(sessions: StoredSession[]): string {
  const headers = [
    "recorded_at",
    "device_id",
    "session_id",
    "trigger_type",
    "duration_sec",
    "bpm_before",
    "bpm_after",
    "recovery_delta_bpm",
    "rmssd_before",
    "rmssd_after",
    "recovery_delta_rmssd",
  ];

  const rows = sessions.map((s) =>
    [
      s.recorded_at,
      s.device_id,
      s.session_id,
      s.trigger_type,
      s.duration_sec,
      s.bpm_before,
      s.bpm_after,
      s.recovery_delta_bpm,
      s.rmssd_before,
      s.rmssd_after,
      s.recovery_delta_rmssd,
    ]
      .map(escapeCsvCell)
      .join(","),
  );

  return [headers.join(","), ...rows].join("\r\n");
}

export function downloadSessionsCsv(sessions: StoredSession[]): void {
  const csv = sessionsToCsv(sessions);
  const blob = new Blob([csv], { type: "text/csv;charset=utf-8;" });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = `asha-recovery-sessions-${new Date().toISOString().slice(0, 10)}.csv`;
  document.body.appendChild(a);
  a.click();
  a.remove();
  URL.revokeObjectURL(url);
}
