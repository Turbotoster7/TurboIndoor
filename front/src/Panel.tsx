import { useEffect, useMemo, useRef, useState } from 'react'
import { clamp, fitOf, inside, isEmpty, render, SAMPLE, SIZE, type Block, type IconBlock } from './engine'
import { resizeIcon } from './pictures'

const PAD = 2 // the frame, in LEDs
type Guide = { x?: number; y?: number }
type Drag = { id: number; mode: 'move' | 'slow' | 'size'; start: Block; px: number; py: number; moved: boolean; exact: Block[]; touch: boolean }
type Props = {
  blocks: Block[]; selected: string | null; pitch: number; celebrate: number
  onSelect: (id: string | null) => void; onChange: (b: Block, key: string) => void; onSlowHint: () => void
}

function snap(pos: number, size: number, others: [number, number][]): { v: number; g?: number } {
  let best: { v: number; g?: number } = { v: pos }, dist = 9
  const tryAt = (v: number, g: number, reach: number) => {
    const d = Math.abs(v - pos)
    if (d <= reach && d < dist && v >= 0 && v + size <= SIZE) { dist = d; best = { v, g } }
  }
  tryAt(0, 0, 1); tryAt(SIZE - size, SIZE, 1); tryAt(Math.floor((SIZE - size) / 2), SIZE / 2, 1)
  for (const [a, n] of others) { tryAt(a, a, 1); tryAt(a + n - size, a + n, 1); tryAt(a + n + 1, a + n, 1); tryAt(a - size - 1, a, 1) }
  return best
}

export default function Panel({ blocks, selected, pitch, celebrate, onSelect, onChange, onSlowHint }: Props) {
  const canvas = useRef<HTMLCanvasElement>(null), spill = useRef<HTMLCanvasElement>(null), loupe = useRef<HTMLCanvasElement>(null)
  const wrap = useRef<HTMLDivElement>(null), drag = useRef<Drag | null>(null), gesture = useRef(0)
  const [live, setLive] = useState<{ x: number; y: number; finger: boolean; size: boolean } | null>(null)
  const [guide, setGuide] = useState<Guide>({})
  const { frame } = useMemo(() => render(blocks, SAMPLE), [blocks])
  const sel = blocks.find(b => b.id === selected) ?? null
  const bad = useMemo(() => sel !== null && (isEmpty(sel) || fitOf(sel) !== 'ok'), [sel])
  const full = (SIZE + PAD * 2) * pitch
  const latest = useRef(frame)
  latest.current = frame

  // LEDs
  const paint = (rows: number) => {
    const c = canvas.current!, dpr = window.devicePixelRatio || 1, p = Math.round(pitch * dpr), n = p * SIZE
    if (c.width !== n) c.width = c.height = n
    const g = c.getContext('2d')!, f = latest.current, r = (p * (pitch < 6 ? 0.86 : 0.78)) / 2
    g.fillStyle = '#04070F'
    g.fillRect(0, 0, n, n)
    const lit = new Map<string, Path2D>(), halo = new Map<string, Path2D>()
    for (let y = 0; y < SIZE; y++) for (let x = 0; x < SIZE; x++) {
      const i = (y * SIZE + x) * 3, on = y < rows && (f[i] || f[i + 1] || f[i + 2])
      const key = on ? `rgb(${f[i]},${f[i + 1]},${f[i + 2]})` : '#0E1424'
      if (on) {
        let h = halo.get(key)
        if (!h) halo.set(key, (h = new Path2D()))
        h.moveTo(x * p + p / 2 + p, y * p + p / 2)
        h.arc(x * p + p / 2, y * p + p / 2, p, 0, 7)
      }
      let path = lit.get(key)
      if (!path) lit.set(key, (path = new Path2D()))
      path.moveTo(x * p + p / 2 + r, y * p + p / 2)
      path.arc(x * p + p / 2, y * p + p / 2, r, 0, 7)
    }
    g.globalAlpha = 0.2
    for (const [color, path] of halo) { g.fillStyle = color; g.fill(path) }
    g.globalAlpha = 1
    for (const [color, path] of lit) { g.fillStyle = color; g.fill(path) }
    const s = spill.current!.getContext('2d')!, img = s.createImageData(SIZE, SIZE)
    for (let i = 0; i < SIZE * SIZE; i++) if (Math.floor(i / SIZE) < rows) img.data.set([f[i * 3], f[i * 3 + 1], f[i * 3 + 2], 255], i * 4)
    s.putImageData(img, 0, 0)
  }
  useEffect(() => paint(SIZE), [frame, pitch])

  // "The panel took it": the rows light up from top to bottom.
  useEffect(() => {
    if (!celebrate || matchMedia('(prefers-reduced-motion: reduce)').matches) return
    const t0 = performance.now()
    let id = 0
    const step = (t: number) => { const rows = Math.floor((t - t0) / 10); paint(Math.min(rows, SIZE)); if (rows < SIZE) id = requestAnimationFrame(step) }
    id = requestAnimationFrame(step)
    return () => { cancelAnimationFrame(id); paint(SIZE) }
  }, [celebrate])

  useEffect(() => {
    if (!live?.finger || !loupe.current || !sel) return
    const g = loupe.current.getContext('2d')!, z = 8, n = 16
    const cx = clamp(Math.round(sel.x + (live.size ? sel.width : sel.width / 2)) - n / 2, 0, SIZE - n)
    const cy = clamp(Math.round(sel.y + (live.size ? sel.height : sel.height / 2)) - n / 2, 0, SIZE - n)
    g.fillStyle = '#04070F'
    g.fillRect(0, 0, 128, 128)
    for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) {
      const i = ((y + cy) * SIZE + x + cx) * 3
      g.fillStyle = frame[i] || frame[i + 1] || frame[i + 2] ? `rgb(${frame[i]},${frame[i + 1]},${frame[i + 2]})` : '#121829'
      g.beginPath(); g.arc(x * z + z / 2, y * z + z / 2, 3.3, 0, 7); g.fill()
    }
    g.strokeStyle = '#fff'
    g.strokeRect((sel.x - cx) * z - 0.5, (sel.y - cy) * z - 0.5, sel.width * z + 1, sel.height * z + 1)
  })

  const at = (e: React.PointerEvent) => {
    const r = canvas.current!.getBoundingClientRect()
    return { x: (e.clientX - r.left) / pitch, y: (e.clientY - r.top) / pitch }
  }
  const near = (p: { x: number; y: number }) => {
    const reach = 22 / pitch
    return blocks.filter(b => p.x >= b.x - reach && p.x <= b.x + b.width + reach && p.y >= b.y - reach && p.y <= b.y + b.height + reach)
      .map(b => ({ b, d: Math.hypot(Math.max(b.x - p.x, 0, p.x - b.x - b.width), Math.max(b.y - p.y, 0, p.y - b.y - b.height)) }))
      .sort((a, c) => a.d - c.d || a.b.width * a.b.height - c.b.width * c.b.height)[0]?.b
  }

  const down = (e: React.PointerEvent, size = false) => {
    if (e.button !== 0 || drag.current) return
    const p = at(e)
    const exact = blocks.filter(b => p.x >= b.x && p.x < b.x + b.width && p.y >= b.y && p.y < b.y + b.height).reverse()
    const start = size ? sel : exact.length ? exact.find(b => b.id === selected) ?? exact[0] : sel ?? near(p)
    wrap.current!.focus({ preventScroll: true })
    if (!start) { onSelect(null); return }
    wrap.current!.setPointerCapture(e.pointerId)
    gesture.current++
    drag.current = { id: e.pointerId, mode: size ? 'size' : exact.length || !sel ? 'move' : 'slow', start, px: e.clientX, py: e.clientY, moved: false, exact, touch: e.pointerType !== 'mouse' }
  }
  const move = (e: React.PointerEvent) => {
    const d = drag.current
    if (!d || d.id !== e.pointerId) return
    const dx = e.clientX - d.px, dy = e.clientY - d.py
    if (!d.moved) {
      if (Math.hypot(dx, dy) < (d.touch ? 8 : 3)) return
      d.moved = true
      if (d.start.id !== selected) onSelect(d.start.id)
    }
    const s = d.start, k = d.mode === 'slow' ? 2 : 1
    let next: Block, g: Guide = {}
    if (d.mode === 'size') {
      const width = clamp(s.width + Math.round(dx / pitch), 1, SIZE - s.x), height = clamp(s.height + Math.round(dy / pitch), 1, SIZE - s.y)
      if (s.type === 'separator') next = s.width >= s.height ? { ...s, width } : { ...s, height }
      else if (s.type === 'icon') {
        const most = Math.min((SIZE - s.x) / s.width, (SIZE - s.y) / s.height)
        const q = clamp(Math.max(width / s.width, height / s.height), 2 / Math.max(s.width, s.height), most)
        next = resizeIcon(s as IconBlock, Math.max(1, Math.round(s.width * q)), Math.max(1, Math.round(s.height * q)))
      } else next = { ...s, width, height }
    } else {
      next = inside({ ...s, x: s.x + dx / pitch / k, y: s.y + dy / pitch / k })
      if (d.mode === 'move') {
        const others = blocks.filter(b => b.id !== s.id)
        const sx = snap(next.x, s.width, others.map(b => [b.x, b.width])), sy = snap(next.y, s.height, others.map(b => [b.y, b.height]))
        next = { ...next, x: sx.v, y: sy.v }
        g = { x: sx.g, y: sy.g }
      } else onSlowHint()
    }
    setGuide(g)
    const finger = d.touch && d.mode !== 'slow', r = wrap.current!.getBoundingClientRect()
    setLive({ x: e.clientX - r.left, y: e.clientY - r.top, finger, size: d.mode === 'size' })
    onChange(next, 'drag' + gesture.current)
  }
  const up = (e: React.PointerEvent, cancelled = false) => {
    const d = drag.current
    if (d && d.id !== e.pointerId) return
    drag.current = null
    setLive(null)
    setGuide({})
    if (!d || d.moved || cancelled || d.mode === 'size') return
    if (d.exact.length) {
      const i = d.exact.findIndex(b => b.id === selected) // a second tap goes to the block below
      onSelect(d.exact[(i + 1) % d.exact.length].id)
    } else onSelect(near(at(e))?.id ?? null)
  }

  const box = sel && { left: (sel.x + PAD) * pitch, top: (sel.y + PAD) * pitch, width: sel.width * pitch, height: sel.height * pitch }
  return (
    <div className="stage" style={{ width: full, height: full }}>
      <canvas ref={spill} className="spill" width={SIZE} height={SIZE} aria-hidden="true" />
      <i className="br a" /><i className="br b" /><i className="br c" /><i className="br d" />
      <div ref={wrap} className="panel" tabIndex={0} role="application"
        aria-label={sel ? `Panel. Zaznaczony blok: pozycja ${sel.x}, ${sel.y}, rozmiar ${sel.width} na ${sel.height}. Strzałki przesuwają.` : 'Panel. Wybierz blok na liście Warstwy.'}
        onPointerDown={down} onPointerMove={move} onPointerUp={up} onPointerCancel={e => up(e, true)} onContextMenu={e => e.preventDefault()}>
        <canvas ref={canvas} style={{ left: PAD * pitch, top: PAD * pitch, width: SIZE * pitch, height: SIZE * pitch }} />
        {guide.x !== undefined && <i className="guide v" style={{ left: (guide.x + PAD) * pitch }} />}
        {guide.y !== undefined && <i className="guide h" style={{ top: (guide.y + PAD) * pitch }} />}
        {box && <div className={bad ? 'sel bad' : 'sel'} style={box} />}
        {box && sel.type !== 'weatherIcon' && <div className="handle" style={{ left: Math.min(box.left + box.width + 8, full - 8), top: Math.min(box.top + box.height + 8, full - 8) }}
          onPointerDown={e => { e.stopPropagation(); down(e, true) }}><i /></div>}
      </div>
      {live && sel && <div className={`coords ${live.x < full / 2 ? 'rightside' : ''}`}>
        {live.finger && <canvas ref={loupe} width={128} height={128} />}
        <b>{live.size ? `${sel.width} × ${sel.height}` : `x ${sel.x}  y ${sel.y}`}</b>
      </div>}
    </div>
  )
}
