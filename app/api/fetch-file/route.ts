export async function GET(request: Request) {
  const url = new URL(request.url);
  const target = url.searchParams.get("url");

  if (!target) {
    return new Response("Missing url parameter", { status: 400 });
  }

  let parsed: URL;
  try {
    parsed = new URL(target);
  } catch (err) {
    return new Response("Invalid url parameter", { status: 400 });
  }

  if (parsed.protocol !== "http:" && parsed.protocol !== "https:") {
    return new Response("Unsupported protocol", { status: 400 });
  }

  try {
    const upstream = await fetch(parsed.toString(), { cache: "no-cache" });
    if (!upstream.ok) {
      return new Response(`Upstream HTTP ${upstream.status}`, { status: 502 });
    }
    const buffer = await upstream.arrayBuffer();
    const headers = new Headers();
    headers.set(
      "Content-Type",
      upstream.headers.get("content-type") ?? "application/octet-stream"
    );
    headers.set("Cache-Control", "no-store");
    return new Response(buffer, { status: 200, headers });
  } catch (err) {
    return new Response("Upstream fetch failed", { status: 502 });
  }
}
