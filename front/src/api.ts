// Everything the app asks the board for. The contract is described in README.md.
export type Status = { connected: boolean; ssid?: string; ip?: string; mqtt?: boolean; error?: string }
export type Network = { ssid: string; rssi: number; secure: boolean }
export type Place = { lat: number; lon: number }
export interface Api {
  status(): Promise<Status>
  scan(): Promise<Network[]>
  connect(ssid: string, password: string): Promise<void>
  getLayout(): Promise<unknown | null>
  sendLayout(json: string): Promise<void>
  sendPlace(p: Place): Promise<void>
}
export class Rejected extends Error {}

async function ask(method: string, url: string, body?: string, ms = 5000): Promise<Response> {
  const stop = new AbortController()
  const t = setTimeout(() => stop.abort(), ms)
  try {
    const r = await fetch(url, { method, body, signal: stop.signal, cache: 'no-store', headers: body ? { 'Content-Type': 'application/json' } : undefined })
    if (!r.ok) throw new Rejected(String(r.status))
    return r
  } finally { clearTimeout(t) }
}

export const board: Api = {
  async status() {
    const s = await (await ask('GET', '/api/wifi/status', undefined, 4000)).json()
    if (typeof s?.connected !== 'boolean') throw new Error('not the board')
    return s
  },
  async scan() {
    const list = await (await ask('GET', '/api/wifi/scan', undefined, 15000)).json()
    if (!Array.isArray(list)) throw new Error('bad list')
    const best = new Map<string, Network>()
    for (const n of list as Network[]) if (n?.ssid && (best.get(n.ssid)?.rssi ?? -999) < n.rssi) best.set(n.ssid, n)
    return [...best.values()].sort((a, b) => b.rssi - a.rssi)
  },
  async connect(ssid, password) { await ask('POST', '/api/wifi', JSON.stringify({ ssid, password }), 15000) },
  async getLayout() { // null: the board has none
    try { return await (await ask('GET', '/api/layout')).json() } catch (e) { if (e instanceof Rejected && e.message === '404') return null; throw e }
  },
  async sendLayout(json) { await ask('POST', '/api/layout', json, 10000) },
  async sendPlace(p) { await ask('POST', '/api/location', JSON.stringify(p)) },
}

const wait = (ms: number) => new Promise(r => setTimeout(r, ms))
let demoStatus: Status = { connected: false }
export const demo: Api = {
  async status() { await wait(150); return demoStatus },
  async scan() {
    await wait(1200)
    return [{ ssid: 'Dom', rssi: -48, secure: true }, { ssid: 'Sasiedzi_5G', rssi: -71, secure: true }, { ssid: 'Kawiarnia', rssi: -83, secure: false }]
  },
  async connect(ssid, password) {
    await wait(1500)
    demoStatus = password === 'zle' ? { connected: false, error: 'password' } : { connected: true, ssid, ip: '192.168.1.42', mqtt: true }
  },
  async getLayout() { return null },
  async sendLayout() { await wait(700) },
  async sendPlace() { await wait(400) },
}
