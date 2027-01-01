import { useEffect, useRef, type ReactNode } from 'react'
import { getFont, render, SAMPLE, SIZE, textSize, type Block, type FontName } from './engine'

const PATHS: Record<string, string> = {
  undo: 'M8 5 4 9l4 4M4 9h10a5 5 0 0 1 0 10h-3', redo: 'm16 5 4 4-4 4M20 9H10a5 5 0 0 0 0 10h3',
  sun: 'M12 8a4 4 0 1 0 0 8 4 4 0 0 0 0-8M12 2v2M12 20v2M2 12h2M20 12h2M5 5l1.4 1.4M17.6 17.6 19 19M19 5l-1.4 1.4M6.4 17.6 5 19',
  settings: 'M4 7h9M17 7h3M4 17h3M11 17h9M15 5v4M9 15v4', close: 'M6 6l12 12M18 6 6 18', plus: 'M12 5v14M5 12h14', minus: 'M5 12h14',
  up: 'm6 14 6-6 6 6', down: 'm6 10 6 6 6-6', left: 'm14 6-6 6 6 6', right: 'm10 6 6 6-6 6',
  trash: 'M5 7h14M10 7V4h4v3M7 7l1 13h8l1-13', copy: 'M9 9h11v11H9zM15 9V4H4v11h5', check: 'm5 12 5 5 9-10', warn: 'M12 4 2.5 20h19zM12 10v4M12 17v.5',
  text: 'M5 7V5h14v2M12 5v14M9 19h6', separator: 'M4 12h16M4 9v6M20 9v6', icon: 'M4 4h16v16H4zM4 16l5-5 4 4 3-3 4 4M15 8.5v.5',
  weather: 'M7 18h10a4 4 0 0 0 .6-7.9A6 6 0 0 0 6.2 11.5 3.3 3.3 0 0 0 7 18', wifi: 'M3 9a13 13 0 0 1 18 0M6.5 13a8 8 0 0 1 11 0M10 16.8a3 3 0 0 1 4 0M12 20v.1',
  clock: 'M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18M12 7v5l3 3',
  pin: 'M12 21s7-6.2 7-11a7 7 0 1 0-14 0c0 4.800 7 11 7 11M12 7.500a2.500 2.500 0 1 0 0 5 2.500 2.500 0 0 0 0-5', panel: 'M4 4h16v16H4zM8 8v.1M12 8v.1M16 8v.1M8 12v.1M12 12v.1M16 12v.1M8 16v.1M12 16v.1M16 16v.1',
  w8: 'M4 17a9 9 0 1 1 16 0M12 14l4-5M4 17h3M17 17h3', w9: 'M3 9h11a3 3 0 1 0-3-3M3 13h15a3 3 0 1 1-3 3M3 17h6', snow: 'M12 3v18M4.200 7.500l15.600 9M19.800 7.500l-15.600 9', code: 'm8 7-5 5 5 5M16 7l5 5-5 5M14 4l-4 16',
  w0: 'M10 14V5a2 2 0 0 1 4 0v9a4 4 0 1 1-4 0M12 9v8', w1: 'M12 3s6 6.500 6 11a6 6 0 0 1-12 0c0-4.500 6-11 6-11',
  w5: 'M7 14h10a4 4 0 0 0 .6-7.900A6 6 0 0 0 6.200 7.500 3.300 3.300 0 0 0 7 14M8 18l-1 3M13 18l-1 3M18 18l-1 3',
  w6: 'M12 8a4 4 0 1 0 0 8 4 4 0 0 0 0-8M12 2v2M12 20v2M2 12h2M20 12h2M5 5l1.400 1.400M17.600 17.600 19 19M19 5l-1.400 1.400M6.400 17.600 5 19',
  upload: 'M12 16V4M7 9l5-5 5 5M4 15v5h16v-5',
  lock: 'M6 11h12v9H6zM9 11V8a3 3 0 0 1 6 0v3', layers: 'm12 4 9 5-9 5-9-5zM3 14l9 5 9-5', eraser: 'm4 15 9-9 7 7-7 7H9zM9 20h11',
}
export const Icon = ({ name }: { name: string }) => (
  <svg className="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.75" strokeLinecap="square" aria-hidden="true"><path d={PATHS[name]} /></svg>
)

export function Btn({ kind = 'ghost', icon, children, label, ...rest }:
  { kind?: 'primary' | 'ghost' | 'quiet' | 'danger'; icon?: string; label?: string } & React.ButtonHTMLAttributes<HTMLButtonElement>) {
  return <button type="button" aria-label={label} title={label} {...rest} className={`btn ${kind} ${children ? '' : 'square'} ${rest.className ?? ''}`}>
    {icon && <Icon name={icon} />}{children && <span>{children}</span>}
  </button>
}

/** Repeats while held, like a key on a keyboard. A short tap counts on release, so scrolling over it changes nothing. */
export function Hold({ onStep, ...rest }: { onStep: () => void; icon: string; label: string; disabled?: boolean }) {
  const step = useRef(onStep), timer = useRef(0), did = useRef(false)
  step.current = onStep
  const stop = () => window.clearTimeout(timer.current)
  useEffect(() => stop, [])
  const tick = (ms: number) => { timer.current = window.setTimeout(() => { did.current = true; step.current(); tick(90) }, ms) }
  return <Btn {...rest} onClick={() => { if (!did.current) step.current(); did.current = false }}
    onPointerDown={e => { did.current = false; if (e.button === 0) { stop(); tick(400) } }}
    onPointerUp={stop} onPointerLeave={stop} onPointerCancel={stop} onContextMenu={e => e.preventDefault()} />
}

export function Stepper({ label, value, min, max, onChange }: { label: string; value: number; min: number; max: number; onChange: (v: number) => void }) {
  const set = (v: number) => onChange(Math.max(min, Math.min(max, v)))
  return <div className="stepper">
    <label><span className="lab">{label}</span>
      <input key={value} inputMode="numeric" defaultValue={value} onFocus={e => e.target.select()}
        onKeyDown={e => { if (e.key === 'Enter') e.currentTarget.blur() }}
        onBlur={e => { const v = parseInt(e.target.value, 10); if (Number.isFinite(v)) set(v); e.target.value = String(value) }} /></label>
    <Hold icon="minus" label={`${label}: mniej`} disabled={value <= min} onStep={() => set(value - 1)} />
    <Hold icon="plus" label={`${label}: więcej`} disabled={value >= max} onStep={() => set(value + 1)} />
  </div>
}

export function Dialog({ title, onClose, children, side = false, keep = false }: { title: string; keep?: boolean; onClose: () => void; children: ReactNode; side?: boolean }) {
  const ref = useRef<HTMLDialogElement>(null)
  useEffect(() => { const d = ref.current!; const back = document.activeElement as HTMLElement | null; d.showModal(); return () => { d.close(); back?.focus?.() } }, [])
  return <dialog ref={ref} className={side ? 'side' : 'sheet'} aria-label={title}
    onCancel={e => { e.preventDefault(); onClose() }} onPointerDown={e => { if (!keep && e.target === ref.current) onClose() }}>
    <div className="dlg"><header><h2>{title}</h2><Btn kind="quiet" icon="close" label="Zamknij" onClick={onClose} /></header>
      <div className="dlgbody">{children}</div></div>
  </dialog>
}

export function Mini({ blocks, scale = 2 }: { blocks: Block[]; scale?: number }) {
  const ref = useRef<HTMLCanvasElement>(null)
  useEffect(() => {
    const g = ref.current!.getContext('2d')!, { frame } = render(blocks, SAMPLE), img = g.createImageData(SIZE, SIZE)
    for (let i = 0; i < SIZE * SIZE; i++) img.data.set([frame[i * 3], frame[i * 3 + 1], frame[i * 3 + 2], 255], i * 4)
    g.putImageData(img, 0, 0)
  }, [blocks])
  return <canvas ref={ref} width={SIZE} height={SIZE} className="mini" style={{ width: SIZE * scale, height: SIZE * scale }} aria-hidden="true" />
}

/** The panel's own weather icon, for the sample weather. */
export function WeatherPicture({ id, scale = 3 }: { id: number; scale?: number }) {
  const ref = useRef<HTMLCanvasElement>(null)
  useEffect(() => {
    const g = ref.current!.getContext('2d')!, { frame } = render([{ type: 'weatherIcon', id: 'w', key: id, x: 0, y: 0, width: 16, height: 16 }], SAMPLE)
    for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) { const i = (y * SIZE + x) * 3; g.fillStyle = `rgb(${frame[i]},${frame[i + 1]},${frame[i + 2]})`; g.fillRect(x, y, 1, 1) }
  }, [id])
  return <canvas ref={ref} width={16} height={16} className="mini" style={{ width: 16 * scale, height: 16 * scale }} aria-hidden="true" />
}

/** Text in the panel's own letters. */
export function PixelText({ text, font, scale = 2, color = '#E6ECF5', max = 60 }: { text: string; font: FontName; scale?: number; color?: string; max?: number }) {
  const ref = useRef<HTMLCanvasElement>(null)
  const f = getFont(font), w = Math.max(1, Math.min(textSize(text, font)[0], max))
  useEffect(() => {
    const g = ref.current!.getContext('2d')!
    g.clearRect(0, 0, w, f.height)
    g.fillStyle = color
    let x = 0
    for (const ch of text) {
      const gl = f.glyphs.get(ch.codePointAt(0)!) ?? f.glyphs.get(63)!
      gl.rows.forEach((bits, r) => { for (let c = 0; c < gl.width; c++) if (bits & (0x8000 >> c)) g.fillRect(x + c, r, 1, 1) })
      x += gl.width
      if (x > w) break
    }
  }, [text, font, color, w, f])
  return <canvas ref={ref} width={w} height={f.height} className="mini" style={{ width: w * scale, height: f.height * scale }} aria-hidden="true" />
}
