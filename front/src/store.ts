import { useCallback, useState } from 'react'
import { fromBoard, toBoard, type Layout } from './engine'

type History = { past: Layout[]; now: Layout; future: Layout[]; key: string; at: number }

/** Undo/redo. Changes with the same key, quickly one after another, are one step. */
export function useHistory(first: Layout) {
  const [h, set] = useState<History>({ past: [], now: first, future: [], key: '', at: 0 })
  const change = useCallback((next: Layout | ((l: Layout) => Layout), key = '') => set(old => {
    const now = typeof next === 'function' ? next(old.now) : next
    if (now === old.now) return old
    const at = Date.now(), join = key !== '' && key === old.key && at - old.at < 1200
    return { past: join ? old.past : [...old.past.slice(-99), old.now], now, future: [], key, at }
  }), [])
  const undo = useCallback(() => set(o => o.past.length ? { past: o.past.slice(0, -1), now: o.past[o.past.length - 1], future: [o.now, ...o.future], key: '', at: 0 } : o), [])
  const redo = useCallback(() => set(o => o.future.length ? { past: [...o.past, o.now], now: o.future[0], future: o.future.slice(1), key: '', at: 0 } : o), [])
  return { layout: h.now, change, undo, redo, canUndo: h.past.length > 0, canRedo: h.future.length > 0 }
}

export type Saved = { layout: Layout; sent: string | null; city: string | null; started: boolean }
const KEY = 'turboindoor'
export const EMPTY: Layout = { brightness: 60, blocks: [] }

const pack = (l: Layout) => ({ system: { Brightnes: l.brightness }, blocks: l.blocks })
function unpack(d: { layout?: unknown; sent?: unknown; city?: unknown; started?: unknown }): Saved | null {
  const layout = fromBoard(d?.layout)
  return layout && {
    layout, sent: typeof d.sent === 'string' ? d.sent : null, city: typeof d.city === 'string' ? d.city : null, started: d.started === true,
  }
}

export let storageWorks = true
export function load(): Saved {
  // After the change of the board's address the work comes along in the link.
  const m = location.hash.match(/^#d=(.+)$/)
  if (m) {
    history.replaceState(null, '', location.pathname + location.search)
    try {
      const got = unpack(JSON.parse(new TextDecoder().decode(Uint8Array.from(atob(decodeURIComponent(m[1])), c => c.charCodeAt(0)))))
      if (got) return got
    } catch { /* a broken link: start with what is here */ }
  }
  try {
    const got = unpack(JSON.parse(localStorage.getItem(KEY) ?? 'null') ?? {})
    if (got) return got
  } catch { /* nothing saved */ }
  return { layout: EMPTY, sent: null, city: null, started: false }
}
export function save(s: Saved): boolean {
  try { localStorage.setItem(KEY, JSON.stringify({ ...s, layout: pack(s.layout) })); storageWorks = true } catch { storageWorks = false }
  return storageWorks
}
export function linkWithWork(address: string, s: Saved): string {
  const bytes = new TextEncoder().encode(JSON.stringify({ ...s, layout: JSON.parse(toBoard(s.layout)) }))
  return `http://${address}/#d=${encodeURIComponent(btoa(String.fromCharCode(...bytes)))}`
}
