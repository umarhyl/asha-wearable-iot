"use client";

import {
  Bar,
  BarChart,
  CartesianGrid,
  Legend,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from "recharts";
import { downloadSessionsCsv } from "@/lib/csv";
import type { StoredSession } from "@/types/asha";

interface RecoveryAnalyticsProps {
  sessions: StoredSession[];
}

export function RecoveryAnalytics({ sessions }: RecoveryAnalyticsProps) {
  const avgDeltaBpm =
    sessions.length > 0
      ? sessions.reduce((acc, s) => acc + s.recovery_delta_bpm, 0) / sessions.length
      : 0;
  const avgDeltaRmssd =
    sessions.length > 0
      ? sessions.reduce((acc, s) => acc + s.recovery_delta_rmssd, 0) / sessions.length
      : 0;

  const chartData = [...sessions]
    .slice(0, 8)
    .reverse()
    .map((s) => ({
      name: s.session_id,
      bpmBefore: s.bpm_before,
      bpmAfter: s.bpm_after,
      rmssdBefore: s.rmssd_before,
      rmssdAfter: s.rmssd_after,
    }));

  return (
    <section aria-label="Analitik Recovery Delta" className="swiss-panel rounded-md p-4 sm:p-5">
      <div className="flex flex-col gap-3 border-b border-[#E4E4DE] pb-3.5 sm:flex-row sm:items-center sm:justify-between">
        <div>
          <h2 className="text-sm font-semibold text-[#141413]">
            Recovery Delta &amp; Riwayat Sesi
          </h2>
          <p className="text-xs text-[#575752]">
            Perbandingan BPM dan HRV (RMSSD) sebelum vs sesudah sesi napas haptik
          </p>
        </div>

        <button
          type="button"
          disabled={sessions.length === 0}
          onClick={() => downloadSessionsCsv(sessions)}
          className="cursor-pointer self-start rounded border border-[#141413] bg-white px-3 py-1.5 text-xs font-semibold text-[#141413] transition-colors hover:bg-[#141413] hover:text-white focus-visible:outline-none focus-visible:ring-1 focus-visible:ring-[#141413] disabled:cursor-not-allowed disabled:opacity-40 sm:self-auto"
        >
          Export CSV ({sessions.length})
        </button>
      </div>

      {/* Summary Row */}
      <div className="mt-4 grid grid-cols-1 divide-y divide-[#E4E4DE] rounded border border-[#E4E4DE] bg-[#F7F7F5] sm:grid-cols-3 sm:divide-x sm:divide-y-0">
        <div className="p-3.5">
          <div className="text-[11px] font-medium uppercase tracking-wider text-[#575752]">
            Total Sesi
          </div>
          <div className="font-mono-num mt-1 text-2xl font-semibold text-[#141413]">
            {sessions.length}
          </div>
        </div>

        <div className="p-3.5">
          <div className="text-[11px] font-medium uppercase tracking-wider text-[#575752]">
            Mean ΔBPM
          </div>
          <div
            className={`font-mono-num mt-1 text-2xl font-semibold ${
              sessions.length === 0
                ? "text-[#76766F]"
                : avgDeltaBpm <= 0
                  ? "text-[#15803D]"
                  : "text-[#B45309]"
            }`}
          >
            {sessions.length > 0 ? `${avgDeltaBpm > 0 ? "+" : ""}${avgDeltaBpm.toFixed(1)} bpm` : "--"}
          </div>
        </div>

        <div className="p-3.5">
          <div className="text-[11px] font-medium uppercase tracking-wider text-[#575752]">
            Mean ΔRMSSD
          </div>
          <div
            className={`font-mono-num mt-1 text-2xl font-semibold ${
              sessions.length === 0
                ? "text-[#76766F]"
                : avgDeltaRmssd >= 0
                  ? "text-[#0F766E]"
                  : "text-[#C81E1E]"
            }`}
          >
            {sessions.length > 0
              ? `${avgDeltaRmssd > 0 ? "+" : ""}${avgDeltaRmssd.toFixed(1)} ms`
              : "--"}
          </div>
        </div>
      </div>

      {/* Before vs After Bar Charts */}
      {chartData.length > 0 && (
        <div className="mt-5 grid grid-cols-1 gap-4 lg:grid-cols-2">
          <div className="rounded border border-[#E4E4DE] bg-[#FAFAF8] p-3.5">
            <h3 className="mb-2 text-xs font-semibold text-[#141413]">BPM: Before vs After</h3>
            <div className="h-48 w-full">
              <ResponsiveContainer width="100%" height="100%">
                <BarChart data={chartData} margin={{ top: 4, right: 8, left: -18, bottom: 0 }}>
                  <CartesianGrid stroke="#ECECE7" strokeDasharray="2 3" vertical={false} />
                  <XAxis dataKey="name" tick={{ fill: "#76766F", fontSize: 10 }} tickLine={false} />
                  <YAxis tick={{ fill: "#76766F", fontSize: 10 }} axisLine={false} tickLine={false} />
                  <Tooltip
                    contentStyle={{
                      backgroundColor: "#FFFFFF",
                      borderColor: "#CFCFC7",
                      borderRadius: "4px",
                      fontSize: "12px",
                      color: "#141413",
                    }}
                  />
                  <Legend wrapperStyle={{ fontSize: "11px" }} />
                  <Bar dataKey="bpmBefore" name="Before" fill="#A8A29E" radius={[2, 2, 0, 0]} />
                  <Bar dataKey="bpmAfter" name="After" fill="#141413" radius={[2, 2, 0, 0]} />
                </BarChart>
              </ResponsiveContainer>
            </div>
          </div>

          <div className="rounded border border-[#E4E4DE] bg-[#FAFAF8] p-3.5">
            <h3 className="mb-2 text-xs font-semibold text-[#141413]">RMSSD: Before vs After</h3>
            <div className="h-48 w-full">
              <ResponsiveContainer width="100%" height="100%">
                <BarChart data={chartData} margin={{ top: 4, right: 8, left: -18, bottom: 0 }}>
                  <CartesianGrid stroke="#ECECE7" strokeDasharray="2 3" vertical={false} />
                  <XAxis dataKey="name" tick={{ fill: "#76766F", fontSize: 10 }} tickLine={false} />
                  <YAxis tick={{ fill: "#76766F", fontSize: 10 }} axisLine={false} tickLine={false} />
                  <Tooltip
                    contentStyle={{
                      backgroundColor: "#FFFFFF",
                      borderColor: "#CFCFC7",
                      borderRadius: "4px",
                      fontSize: "12px",
                      color: "#141413",
                    }}
                  />
                  <Legend wrapperStyle={{ fontSize: "11px" }} />
                  <Bar dataKey="rmssdBefore" name="Before" fill="#A8A29E" radius={[2, 2, 0, 0]} />
                  <Bar dataKey="rmssdAfter" name="After" fill="#0F766E" radius={[2, 2, 0, 0]} />
                </BarChart>
              </ResponsiveContainer>
            </div>
          </div>
        </div>
      )}

      {/* Session Table */}
      <div className="mt-5 overflow-x-auto">
        {sessions.length === 0 ? (
          <div className="swiss-well rounded p-6 text-center text-xs text-[#575752]">
            Belum ada riwayat sesi. Sesi otomatis tersimpan begitu panduan napas haptik selesai.
          </div>
        ) : (
          <table className="w-full min-w-[660px] text-left text-xs">
            <thead>
              <tr className="border-b border-[#141413] text-[11px] uppercase tracking-wider text-[#575752]">
                <th className="py-2 pr-3 font-semibold">Waktu</th>
                <th className="py-2 pr-3 font-semibold">Session ID</th>
                <th className="py-2 pr-3 font-semibold">Trigger</th>
                <th className="py-2 pr-3 font-semibold">Durasi</th>
                <th className="py-2 pr-3 font-semibold">BPM</th>
                <th className="py-2 pr-3 font-semibold">ΔBPM</th>
                <th className="py-2 pr-3 font-semibold">RMSSD</th>
                <th className="py-2 font-semibold">ΔRMSSD</th>
              </tr>
            </thead>
            <tbody className="font-mono-num divide-y divide-[#E4E4DE] text-[#141413]">
              {sessions.map((s) => (
                <tr key={`${s.device_id}-${s.session_id}`} className="hover:bg-[#F7F7F5]">
                  <td className="py-2.5 pr-3 text-[#575752]">
                    {new Date(s.recorded_at).toLocaleTimeString("id-ID", { hour12: false })}
                  </td>
                  <td className="py-2.5 pr-3 font-semibold">{s.session_id}</td>
                  <td className="py-2.5 pr-3 text-[#575752]">{s.trigger_type}</td>
                  <td className="py-2.5 pr-3">{s.duration_sec}s</td>
                  <td className="py-2.5 pr-3">
                    {s.bpm_before.toFixed(1)} &rarr; {s.bpm_after.toFixed(1)}
                  </td>
                  <td
                    className={`py-2.5 pr-3 font-semibold ${
                      s.recovery_delta_bpm <= 0 ? "text-[#15803D]" : "text-[#B45309]"
                    }`}
                  >
                    {s.recovery_delta_bpm > 0 ? "+" : ""}
                    {s.recovery_delta_bpm.toFixed(1)}
                  </td>
                  <td className="py-2.5 pr-3">
                    {s.rmssd_before.toFixed(1)} &rarr; {s.rmssd_after.toFixed(1)}
                  </td>
                  <td
                    className={`py-2.5 font-semibold ${
                      s.recovery_delta_rmssd >= 0 ? "text-[#0F766E]" : "text-[#C81E1E]"
                    }`}
                  >
                    {s.recovery_delta_rmssd > 0 ? "+" : ""}
                    {s.recovery_delta_rmssd.toFixed(1)}
                  </td>
                </tr>
              ))}
            </tbody>
          </table>
        )}
      </div>
    </section>
  );
}
