import { Linking } from 'react-native';

const PORT = 8790;

// The Mac that serves this app is the Mac that talks to the watch.
export async function guessMac() {
  try {
    const url = await Linking.getInitialURL();
    return url?.match(/^[a-z+]+:\/\/([^/:?#]+)/i)?.[1] ?? '';
  } catch {
    return '';
  }
}

export async function call(mac, path, { token, body, timeoutMs = 10000 } = {}) {
  const stop = new AbortController();
  const timer = setTimeout(() => stop.abort(), timeoutMs);
  try {
    const res = await fetch(`http://${mac}:${PORT}${path}`, {
      method: body !== undefined ? 'POST' : 'GET',
      headers: {
        ...(token && { Authorization: `Bearer ${token}` }),
        ...(body !== undefined && { 'Content-Type': 'application/json' }),
      },
      body: body !== undefined ? JSON.stringify(body) : undefined,
      signal: stop.signal,
    });
    const data = await res.json();
    if (!res.ok) throw Object.assign(new Error(data.error || 'Request failed'), { status: res.status });
    return data;
  } catch (e) {
    if (e.status) throw e;
    throw new Error('Cannot reach your Mac. Check Wi-Fi and Mac bridge.');
  } finally {
    clearTimeout(timer);
  }
}
