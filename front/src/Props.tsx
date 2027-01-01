import { useRef, useState } from 'react'
import { COLORS, FONTS, MEASURE_NAMES } from './data'
import {
  arrange, byteLength, decodePixels, editContent, encodePixels, fitOf, fitted, hasGlyph, inside, isEmpty, limitBytes, MAX_BYTES, SAMPLE_TIME, shapeOf, SIZE,
  type Block, type FontName, type IconBlock, type RGB,
} from './engine'
import { drawPicture, iconOfSide, PICTURES, resizeIcon } from './pictures'
import { Btn, Dialog, Hold, Mini, PixelText, Stepper, WeatherPicture } from './ui'

const hex = (c: RGB) => '#' + c.map(v => v.toString(16).padStart(2, '0')).join('')
const rgb = (h: string): RGB => [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16)) as RGB
export const NAMES = { text: 'Tekst', separator: 'Linia', icon: 'Ikona', weather: 'Pogoda', weatherIcon: 'Ikona pogody', clock: 'Zegar' }
export const nameOf = (b: Block) => b.type === 'text' ? b.text || 'Pusty tekst' : b.type === 'weather' ? b.label || 'Pogoda bez podpisu'
  : b.type === 'icon' ? PICTURES.find(p => 'pic:' + p.name === b.src)?.label ?? 'Ikona' : b.type === 'weatherIcon' ? (b.key === 4 ? 'Ikona pogody (dziś)' : 'Ikona pogody (teraz)') : b.type === 'clock' ? 'Zegar' : 'Linia'

export function problemOf(b: Block): string | null {
  if (isEmpty(b)) return b.type === 'text' ? 'Wpisz tekst, inaczej panel pominie ten blok.' : 'Wpisz podpis, inaczej panel pominie ten blok.'
  const f = fitOf(b)
  if (f === 'ok') return null
  return b.type === 'weather' && f === 'hidden' ? 'Pomiar nie mieści się w bloku i na panelu go nie widać.' : b.type === 'clock' ? 'Godzina nie mieści się w bloku.' : 'Tekst nie mieści się w bloku.'
}

function Colors({ label, value, onChange }: { label: string; value: RGB; onChange: (c: RGB, key: string) => void }) {
  const own = !COLORS.some(c => hex(c.rgb) === hex(value))
  return <fieldset><legend>{label}</legend><div className="colors">
    {COLORS.map(c => <button key={c.label} type="button" aria-label={c.label} title={c.label} aria-pressed={hex(c.rgb) === hex(value)}
      style={{ background: hex(c.rgb) }} onClick={() => onChange(c.rgb, '')} />)}
    <label className={own ? 'own on' : 'own'}>Własny<input type="color" value={hex(value)} onChange={e => onChange(rgb(e.target.value), 'color' + label)} />
      <i style={{ background: hex(value) }} /></label>
  </div></fieldset>
}

function Fonts({ label, value, sample, onChange }: { label: string; value: FontName; sample: string; onChange: (f: FontName) => void }) {
  return <fieldset><legend>{label}</legend><div className="fonts">
    {FONTS.map(f => <button key={f.name} type="button" aria-pressed={f.name === value} onClick={() => onChange(f.name)}>
      <PixelText text={sample.replace(/\n/g, ' ') || 'Aa'} font={f.name} max={56} /><span>{f.label}</span></button>)}
  </div></fieldset>
}

function Words({ label, value, max, long, fonts, onChange }: { label: string; value: string; max: number; long?: boolean; fonts: FontName; onChange: (s: string) => void }) {
  const missing = [...new Set(Array.from(value).filter(c => !hasGlyph(fonts, c)))], left = max - byteLength(value)
  const T = long ? 'textarea' : 'input'
  return <div className="field"><label><span className="lab">{label}</span>
    <T value={value} onFocus={(e: { target: { select(): void } }) => { if (value === 'Tekst') e.target.select() }} rows={long ? 2 : undefined} onChange={(e: { target: { value: string } }) => onChange(limitBytes(e.target.value, max))} /></label>
    {left < 20 && <p className="hint">{left > 1 ? `Zmieści się jeszcze około ${left} znaków.` : 'To już cały tekst, jaki przyjmie panel.'}</p>}
    {missing.length > 0 && <p className="warnline">Panel nie ma znaku {missing.map(c => `„${c}”`).join(', ')}. Pokaże w tym miejscu „?”.</p>}
  </div>
}

export function PixelEditor({ block, onDone, onClose }: { block: IconBlock; onDone: (pixels: string) => void; onClose: () => void }) {
  const [px, setPx] = useState(() => Uint8Array.from(decodePixels(block.pixels)))
  const [past, setPast] = useState<Uint8Array[]>([])
  const [color, setColor] = useState<RGB>([255, 200, 80])
  const [erase, setErase] = useState(false)
  const last = useRef<[number, number] | null>(null), grid = useRef<HTMLDivElement>(null), finger = useRef(-1)
  const w = block.width, h = block.height
  const dot = (e: React.PointerEvent) => {
    const r = grid.current!.getBoundingClientRect()
    const x = Math.floor(((e.clientX - r.left) / r.width) * w), y = Math.floor(((e.clientY - r.top) / r.height) * h)
    const [x0, y0] = last.current ?? [x, y], n = Math.max(1, Math.abs(x - x0), Math.abs(y - y0))
    last.current = [x, y]
    setPx(old => {
      const next = Uint8Array.from(old)
      for (let i = 0; i <= n; i++) {
        const a = Math.round(x0 + ((x - x0) * i) / n), b = Math.round(y0 + ((y - y0) * i) / n)
        if (a >= 0 && b >= 0 && a < w && b < h) next.set(erase ? [0, 0, 0] : color, (b * w + a) * 3)
      }
      return next
    })
  }
  return <Dialog title="Narysuj ikonę" keep onClose={onClose}>
    <div ref={grid} className="grid" style={{ aspectRatio: `${w}/${h}`, gridTemplateColumns: `repeat(${w},1fr)` }} role="img" aria-label="Obszar rysowania"
      onPointerDown={e => { if (finger.current !== -1) return; finger.current = e.pointerId; e.currentTarget.setPointerCapture(e.pointerId); setPast(p => [...p.slice(-49), px]); last.current = null; dot(e) }}
      onPointerMove={e => { if (e.pointerId === finger.current && last.current) dot(e) }}
      onLostPointerCapture={e => { if (e.pointerId === finger.current) { finger.current = -1; last.current = null } }}>
      {Array.from({ length: w * h }, (_, i) => <i key={i} style={{ background: px[i * 3] || px[i * 3 + 1] || px[i * 3 + 2] ? `rgb(${px[i * 3]},${px[i * 3 + 1]},${px[i * 3 + 2]})` : '#121829' }} />)}
    </div>
    <div className="row">
      <Btn icon="eraser" aria-pressed={erase} onClick={() => setErase(!erase)}>Gumka</Btn>
      <Btn icon="undo" label="Cofnij kreskę" disabled={!past.length} onClick={() => { setPx(past[past.length - 1] as typeof px); setPast(past.slice(0, -1)) }} />
      <Btn icon="trash" onClick={() => { setPast(p => [...p, px]); setPx(new Uint8Array(px.length)) }}>Wyczyść</Btn>
    </div>
    <Colors label="Kolor pędzla" value={color} onChange={c => { setColor(c); setErase(false) }} />
    <Btn kind="primary" onClick={() => onDone(encodePixels(px))}>Gotowe</Btn>
  </Dialog>
}

function IconProps({ b, set, onDraw, onImage }: { b: IconBlock; set: (b: Block, key?: string) => void; onDraw: () => void; onImage: (f: Blob) => void }) {
  const file = useRef<HTMLInputElement>(null)
  const share = (n: number) => Math.round((n * n * 400) / MAX_BYTES)
  const size = (n: number) => set(inside(iconOfSide(b, n)))
  const longer = Math.max(b.width, b.height)
  return <>
    <div className="row wrap">
      <Btn icon="upload" onClick={() => file.current!.click()}>Wgraj PNG lub zdjęcie</Btn>
      <Btn icon="text" onClick={() => onDraw()}>Narysuj</Btn>
      <input ref={file} type="file" accept="image/*" hidden onChange={e => { const f = e.target.files?.[0]; e.target.value = ''; if (f) onImage(f) }} />
    </div>
    <p className="hint">Przezroczyste tło zostanie zgaszone. Najlepiej wychodzą proste, kontrastowe obrazki.</p>
    <fieldset><legend>Gotowe obrazki</legend><div className="pics">
      {PICTURES.map(p => <button key={p.name} type="button" aria-label={p.label} title={p.label} aria-pressed={b.src === 'pic:' + p.name}
        onClick={() => set({ ...b, src: 'pic:' + p.name, pixels: drawPicture(p.name, b.width, b.height) })}>
        <Mini blocks={[{ type: 'icon', id: 'p', x: 0, y: 0, width: 64, height: 64, pixels: drawPicture(p.name, 64, 64) }]} scale={0.5} /></button>)}
    </div></fieldset>
    <fieldset><legend>Rozmiar i zajęta pamięć</legend><div className="seg">
      {[8, 12, 16, 24, 32, 48].map(n => <button key={n} type="button" aria-pressed={longer === n} onClick={() => size(n)}><b>{n}</b><small>do {share(n)}%</small></button>)}
    </div></fieldset>
  </>
}

export type Tab = 'content' | 'color' | 'place'
type PropsArgs = { b: Block; tab?: Tab; set: (b: Block, key?: string) => void; onCopy: () => void; onDelete: () => void; onOrder: (d: 1 | -1) => void; onMeasure: (key: number) => void; onDraw: () => void; onImage: (f: Blob) => void }

export default function Props({ b, tab, set, onCopy, onDelete, onOrder, onMeasure, onDraw, onImage }: PropsArgs) {
  const [tight, setTight] = useState(false)
  const all = tab === undefined, problem = problemOf(b), fix = problem && !isEmpty(b) ? fitted(b) : null
  const edit = (patch: Partial<Block>, key?: string) => set(editContent(b, patch), key && key + b.id)
  const measure = b.type === 'weather' ? MEASURE_NAMES.find(m => m.key === b.key) : null
  return <div className="props">
    {problem && <div className="problem" role="status"><Icn /><p>{problem}</p>{fix && <Btn onClick={() => set(fix)}>Dopasuj</Btn>}</div>}
    {(all || tab === 'content') && <>
      {b.type === 'text' && <>
        <Words label="Tekst" long value={b.text} max={127} fonts={b.font} onChange={text => edit({ text }, 'text')} />
        <Fonts label="Wielkość liter" value={b.font} sample={b.text} onChange={font => edit({ font })} />
      </>}
      {b.type === 'clock' && <>
        <Fonts label="Wielkość cyfr" value={b.font} sample={SAMPLE_TIME} onChange={font => edit({ font })} />
        <p className="hint">Panel sam pobiera godzinę z internetu, a strefę czasową bierze z miejsca ustawionego dla pogody. Zanim ją pobierze, pokazuje --:--.</p>
      </>}
      {b.type === 'weather' && measure !== null && <>
        <label className="field"><span className="lab">Co pokazać</span>
          <select value={b.key} onChange={e => onMeasure(+e.target.value)}>
            {!measure && <option value={b.key}>Nieznany pomiar</option>}
            {[false, true].map(day => <optgroup key={String(day)} label={day ? 'Dziś, na cały dzień' : 'Teraz'}>
              {MEASURE_NAMES.filter(m => !!m.day === day).map(m => <option key={m.key} value={m.key}>{m.label}{day ? ' (dziś)' : ''}</option>)}</optgroup>)}
          </select></label>
        {measure?.note && <p className="hint">{measure.note}</p>}
        <fieldset><legend>Gdzie wartość</legend><div className="seg">
          {([['stacked', 'Pod podpisem'], ['inline', 'Obok podpisu']] as const).map(([k, t]) =>
            <button key={k} type="button" aria-pressed={shapeOf(b) === k} disabled={!b.label} onClick={() => { const n = arrange(b, k); setTight(!n); if (n) set(n) }}>{t}</button>)}
        </div>{tight && <p className="warnline" role="status">Obok się nie zmieści. Skróć podpis.</p>}</fieldset>
        <Words label="Podpis" value={b.label} max={31} fonts={b.font} onChange={label => edit({ label }, 'label')} />
        <Fonts label="Litery podpisu" value={b.font} sample={b.label} onChange={font => edit({ font })} />
        <Fonts label="Cyfry pomiaru" value={b.measureFont} sample="21C" onChange={measureFont => edit({ measureFont })} />
      </>}
      {b.type === 'weatherIcon' && <>
        <fieldset><legend>Którą pogodę pokazać</legend><div className="wicons">
          {([[2, 'Teraz'], [4, 'Na cały dzień']] as const).map(([key, t]) =>
            <button key={key} type="button" aria-pressed={b.key === key} onClick={() => set({ ...b, key })}><WeatherPicture id={key} /><b>{t}</b></button>)}
        </div></fieldset>
        <p className="hint">Panel sam zmienia obrazek razem z pogodą, więc na nim może być inny niż tutaj. {b.key === 2 ? 'W nocy zamiast słońca pokaże księżyc. ' : ''}Dopóki nie pobierze pogody, pokazuje chmurkę ze znakiem zapytania.</p>
      </>}
      {b.type === 'separator' && <>
        <fieldset><legend>Kierunek</legend><div className="seg">
          {[['Pozioma', b.width >= b.height], ['Pionowa', b.width < b.height]].map(([t, on]) =>
            <button key={t as string} type="button" aria-pressed={on as boolean} onClick={() => { if (!on) set(inside({ ...b, width: b.height, height: b.width })) }}>{t}</button>)}
        </div></fieldset>
        <Stepper label="Grubość" value={Math.min(b.width, b.height)} min={1} max={16}
          onChange={v => set(inside(b.width >= b.height ? { ...b, height: Math.min(v, b.width) } : { ...b, width: Math.min(v, b.height - 1) }), 'thick' + b.id)} />
      </>}
      {b.type === 'icon' && <IconProps b={b} set={set} onDraw={onDraw} onImage={onImage} />}
    </>}
    {(all || tab === 'color') && <>
      {b.type === 'icon' && !all && <p className="hint">Kolory ikony zmienisz, wybierając „Narysuj” w zakładce Treść.</p>}
      {b.type === 'weatherIcon' && !all && <p className="hint">Ta ikona ma stałe kolory.</p>}
      {(b.type === 'text' || b.type === 'separator' || b.type === 'clock') && <Colors label="Kolor" value={b.color} onChange={(color, k) => set({ ...b, color }, k && k + b.id)} />}
      {b.type === 'weather' && <>
        <Colors label="Kolor pomiaru" value={b.measureColor} onChange={(measureColor, k) => set({ ...b, measureColor }, k && k + b.id)} />
        <Colors label="Kolor podpisu" value={b.color} onChange={(color, k) => set({ ...b, color }, k && k + b.id)} />
      </>}
    </>}
    {(all || tab === 'place') && <Place b={b} set={set} />}
    {(all || tab === 'place') && <fieldset><legend>Gdy bloki się zasłaniają</legend><div className="row">
      <Btn onClick={() => onOrder(1)}>Na wierzch</Btn><Btn onClick={() => onOrder(-1)}>Pod spód</Btn></div></fieldset>}
    {(all || tab === 'place') && <div className="row wrap">
      <Btn icon="copy" onClick={onCopy}>Duplikuj</Btn>
      <Btn kind="danger" icon="trash" onClick={onDelete}>Usuń</Btn>
    </div>}
  </div>
}
const Icn = () => <svg className="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.75" aria-hidden="true"><path d="M12 4 2.500 20h19zM12 10v4M12 17v.5" /></svg>

function Place({ b, set }: { b: Block; set: (b: Block, key?: string) => void }) {
  const go = (dx: number, dy: number) => set(inside({ ...b, x: b.x + dx, y: b.y + dy }), 'nudge' + b.id)
  const icon = b.type === 'icon'
  const size = (patch: { width?: number; height?: number }) => {
    if (!icon) return set(inside({ ...b, ...patch }), 'size' + b.id)
    const q = patch.width ? patch.width / b.width : patch.height! / b.height
    set(inside(resizeIcon(b, patch.width ?? Math.max(1, Math.round(b.width * q)), patch.height ?? Math.max(1, Math.round(b.height * q)))), 'size' + b.id)
  }
  const fixed = b.type === 'weatherIcon'
  return <fieldset><legend>{fixed ? 'Położenie' : 'Położenie i rozmiar'}</legend><div className="place">
    <div className="pad">
      <Hold icon="up" label="W górę" onStep={() => go(0, -1)} /><Hold icon="left" label="W lewo" onStep={() => go(-1, 0)} />
      <Hold icon="right" label="W prawo" onStep={() => go(1, 0)} /><Hold icon="down" label="W dół" onStep={() => go(0, 1)} />
    </div>
    <div className="steppers">
      <Stepper label="Od lewej" value={b.x} min={0} max={SIZE - b.width} onChange={x => set({ ...b, x }, 'nudge' + b.id)} />
      <Stepper label="Od góry" value={b.y} min={0} max={SIZE - b.height} onChange={y => set({ ...b, y }, 'nudge' + b.id)} />
      {!fixed && <><Stepper label="Szerokość" value={b.width} min={1} max={SIZE} onChange={width => size({ width })} />
        <Stepper label="Wysokość" value={b.height} min={1} max={SIZE} onChange={height => size({ height })} /></>}
    </div></div>
    {fixed && <p className="hint">Ta ikona ma zawsze 16 × 16.</p>}
  </fieldset>
}
