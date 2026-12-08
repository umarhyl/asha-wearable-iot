import { NextResponse } from "next/server";
import { readSessions, saveSession, validateSessionPayload } from "@/lib/storage";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";

export async function GET() {
  try {
    const sessions = await readSessions();
    return NextResponse.json({ sessions });
  } catch (err) {
    console.error("[API /sessions GET]", err);
    return NextResponse.json({ error: "Failed to read sessions" }, { status: 500 });
  }
}

export async function POST(request: Request) {
  try {
    const body = await request.json();
    const valid = validateSessionPayload(body);
    if (!valid) {
      return NextResponse.json({ error: "Invalid session payload" }, { status: 400 });
    }

    const result = await saveSession(valid);
    return NextResponse.json(result, { status: result.duplicate ? 200 : 201 });
  } catch (err) {
    if (err instanceof SyntaxError) {
      return NextResponse.json({ error: "Malformed JSON body" }, { status: 400 });
    }
    console.error("[API /sessions POST]", err);
    return NextResponse.json({ error: "Failed to save session" }, { status: 500 });
  }
}
