import type { Metadata } from "next";
import { IBM_Plex_Mono, Inter } from "next/font/google";
import "./globals.css";

const inter = Inter({
  subsets: ["latin"],
  weight: ["400", "500", "600", "700"],
  variable: "--font-sans",
  display: "swap",
});

const ibmPlexMono = IBM_Plex_Mono({
  subsets: ["latin"],
  weight: ["400", "500", "600"],
  variable: "--font-mono",
  display: "swap",
});

export const metadata: Metadata = {
  title: "ASHA — Biometric & Haptic Telemetry",
  description:
    "Live PPG heart rate, HRV (RMSSD), MPU6050 motion gating, resonant breathing control, and recovery delta log.",
};

export default function RootLayout({ children }: { children: React.ReactNode }) {
  return (
    <html lang="id" className={`${inter.variable} ${ibmPlexMono.variable}`}>
      <body className="min-h-screen antialiased selection:bg-neutral-900 selection:text-white">
        {children}
      </body>
    </html>
  );
}
