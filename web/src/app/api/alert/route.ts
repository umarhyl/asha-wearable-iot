import { NextResponse } from "next/server";
import type { AlertRequest, AlertResponse } from "@/types/asha";

export const runtime = "nodejs";

// In-memory cooldown map (resets on server restart; sufficient for single-instance deployment)
const lastAlertByDevice = new Map<string, number>();
const COOLDOWN_MS = 60_000;

function validateAlert(raw: unknown): AlertRequest | null {
  if (!raw || typeof raw !== "object") return null;
  const r = raw as Record<string, unknown>;
  if (typeof r.device_id !== "string" || r.device_id.trim().length === 0 || r.device_id.length > 64) {
    return null;
  }
  if (
    typeof r.duration_sec !== "number" ||
    !Number.isFinite(r.duration_sec) ||
    typeof r.bpm !== "number" ||
    !Number.isFinite(r.bpm) ||
    typeof r.rmssd !== "number" ||
    !Number.isFinite(r.rmssd)
  ) {
    return null;
  }
  return {
    device_id: r.device_id.trim(),
    duration_sec: Math.max(0, Math.round(r.duration_sec)),
    bpm: Math.round(r.bpm * 10) / 10,
    rmssd: Math.round(r.rmssd * 10) / 10,
    stress_level: typeof r.stress_level === "string" ? r.stress_level.slice(0, 32) : "HIGH_STRESS",
    is_test: r.is_test === true,
  };
}

export async function POST(request: Request) {
  let payload: AlertRequest | null = null;
  try {
    payload = validateAlert(await request.json());
  } catch {
    return NextResponse.json({ error: "Malformed JSON body" }, { status: 400 });
  }
  if (!payload) {
    return NextResponse.json({ error: "Invalid alert payload" }, { status: 400 });
  }

  const now = Date.now();
  const sentAt = new Date(now).toISOString();
  const prev = lastAlertByDevice.get(payload.device_id) ?? 0;
  if (!payload.is_test && now - prev < COOLDOWN_MS) {
    const res: AlertResponse = {
      delivered: false,
      throttled: true,
      reason: "COOLDOWN_ACTIVE",
      channels: [],
      sent_at: sentAt,
    };
    return NextResponse.json(res, { status: 429 });
  }

  const telegramToken = process.env.TELEGRAM_BOT_TOKEN?.trim();
  const telegramChatId = process.env.TELEGRAM_CHAT_ID?.trim();
  const discordWebhook = process.env.DISCORD_WEBHOOK_URL?.trim();

  if ((!telegramToken || !telegramChatId) && !discordWebhook) {
    const res: AlertResponse = {
      delivered: false,
      reason: "NO_CHANNELS_CONFIGURED",
      channels: [],
      sent_at: sentAt,
    };
    return NextResponse.json(res);
  }

  const prefix = payload.is_test ? "[UJI NOTIFIKASI ASHA]" : "[PERINGATAN STRES TINGGI — ASHA]";
  const message = [
    prefix,
    `Perangkat: ${payload.device_id}`,
    `Status: ${payload.stress_level} selama ${payload.duration_sec} detik`,
    `Biometrik: BPM ${payload.bpm} | HRV (RMSSD) ${payload.rmssd} ms`,
    "Saran: Hentikan aktivitas sejenak dan ikuti panduan napas 4-6 di gelang ASHA.",
  ].join("\n");

  const channels: AlertResponse["channels"] = [];

  if (telegramToken && telegramChatId) {
    try {
      const resp = await fetch(`https://api.telegram.org/bot${telegramToken}/sendMessage`, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ chat_id: telegramChatId, text: message }),
        signal: AbortSignal.timeout(8000),
      });
      channels.push({
        channel: "telegram",
        ok: resp.ok,
        detail: resp.ok ? "Sent" : `HTTP ${resp.status}`,
      });
    } catch (err) {
      channels.push({
        channel: "telegram",
        ok: false,
        detail: err instanceof Error ? err.message : "Network error",
      });
    }
  }

  if (discordWebhook) {
    try {
      const resp = await fetch(discordWebhook, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ content: message }),
        signal: AbortSignal.timeout(8000),
      });
      channels.push({
        channel: "discord",
        ok: resp.ok,
        detail: resp.ok ? "Sent" : `HTTP ${resp.status}`,
      });
    } catch (err) {
      channels.push({
        channel: "discord",
        ok: false,
        detail: err instanceof Error ? err.message : "Network error",
      });
    }
  }

  const delivered = channels.some((c) => c.ok);
  if (delivered && !payload.is_test) {
    lastAlertByDevice.set(payload.device_id, now);
  }

  const res: AlertResponse = {
    delivered,
    reason: delivered ? undefined : "DELIVERY_FAILED",
    channels,
    sent_at: sentAt,
  };
  return NextResponse.json(res, { status: delivered ? 200 : 502 });
}
