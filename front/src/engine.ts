// The simulator's brain: a 1:1 port of main/display (drawText, blocks) and of the checks in layout_parser.
import { rawFonts } from './fonts'
import { iconColors, weatherIcons } from './weatherIcons'

export const SIZE = 64
export const MAX_BYTES = 16 * 1024 // maxLayout in main/device/memory.hpp
export type RGB = [number, number, number]
export type FontName = 'font4x6' | 'font5x7' | 'font6x12' | 'fontRainyHearts'
type Base = { id: string; x: number; y: number; width: number; height: number }
export type TextBlock = Base & { type: 'text'; text: string; font: FontName; color: RGB }
export type SeparatorBlock = Base & { type: 'separator'; color: RGB }
/** src is only for the editor (sharp resizing); the board never gets it */
export type IconBlock = Base & { type: 'icon'; pixels: string; src?: string }
export type WeatherBlock = Base & {
  type: 'weather'; key: number; label: string; font: FontName; measureFont: FontName; color: RGB; measureColor: RGB
}
/** The panel picks the picture itself from the weather code; key: 2 = now, 4 = today. Always 16 x 16. */
export type WeatherIconBlock = Base & { type: 'weatherIcon'; key: number }
export const ICON_SIZE = 16
/** HH:MM; the panel takes the time from the internet and the time zone from the weather */
export type ClockBlock = Base & { type: 'clock'; font: FontName; color: RGB }
export type Block = TextBlock | SeparatorBlock | IconBlock | WeatherBlock | WeatherIconBlock | ClockBlock
export type Layout = { brightness: number; blocks: Block[] }
export type Weather = Record<number, number | null>

// the same table as in main/network/weather.hpp
export const MEASURES: { key: number; unit: string; decimals?: number }[] = [
  { key: 0, unit: 'C' }, { key: 1, unit: '%' }, { key: 2, unit: '' }, { key: 3, unit: '' },
  { key: 4, unit: '' }, { key: 5, unit: '%' }, { key: 6, unit: '' }, { key: 7, unit: 'C' }, { key: 8, unit: 'hPa' },
  { key: 9, unit: 'm/s' }, { key: 10, unit: '%' }, { key: 11, unit: 'mm', decimals: 1 }, { key: 12, unit: 'C' },
  { key: 13, unit: 'C' }, { key: 14, unit: 'mm', decimals: 1 }, { key: 15, unit: 'cm', decimals: 1 },
]

type Glyph = { width: number; rows: number[] }
type Font = { height: number; ascent: number; glyphs: Map<number, Glyph> }
const fonts = Object.fromEntries(Object.entries(rawFonts).map(([name, f]) => [name, {
  height: f.height, ascent: f.ascent, glyphs: new Map(f.glyphs.map(([c, width, rows]) => [c, { width, rows }])),
}])) as Record<string, Font>

export const getFont = (name: string): Font => fonts[name] ?? fonts.font5x7
const QUESTION = 63
const glyph = (f: Font, cp: number) => f.glyphs.get(cp) ?? f.glyphs.get(QUESTION)
export const hasGlyph = (name: string, ch: string) => ch === '\n' || getFont(name).glyphs.has(ch.codePointAt(0)!)

export function textSize(text: string, name: string): [number, number] {
  if (!text) return [0, 0]
  const f = getFont(name)
  let w = 0
  for (const ch of text) w += glyph(f, ch.codePointAt(0)!)?.width ?? 0
  return [w, f.height]
}

type Plot = (x: number, y: number, c: RGB) => void

/** Returns false when some of the text did not fit in the box. */
function drawText(plot: Plot, x: number, y: number, boxW: number, boxH: number, text: string, name: string, color: RGB): boolean {
  const f = getFont(name)
  const right = Math.min(x + boxW, SIZE), bottom = Math.min(y + boxH, SIZE)
  if (y + f.height > bottom) return false
  let cx = x, cy = y
  const newLine = () => { cx = x; cy += f.height; return cy + f.height <= bottom }
  const chars = Array.from(text, c => c.codePointAt(0)!)
  const isBreak = (c: number) => c === 32 || c === 10
  let p = 0
  while (p < chars.length) {
    if (chars[p] === 10) { p++; if (!newLine()) return p >= chars.length; continue }
    if (chars[p] === 32) { p++; if (cx !== x) cx += glyph(f, 32)?.width ?? 0; continue }
    let w = 0
    for (let q = p; q < chars.length && !isBreak(chars[q]); q++) w += glyph(f, chars[q])?.width ?? 0
    if (cx !== x && cx + w > right && !newLine()) return false
    while (p < chars.length && !isBreak(chars[p])) {
      const g = glyph(f, chars[p++])
      if (!g) continue
      if (cx + g.width > right && (cx === x || !newLine())) return false
      g.rows.forEach((bits, r) => {
        for (let c = 0; c < g.width; c++) if (bits & (0x8000 >> c)) plot(cx + c, cy + r, color)
      })
      cx += g.width
    }
  }
  return true
}

/** printf("%.*f"): exact halves go to the even digit. */
export function formatValue(v: number, decimals = 0): string {
  const a = Math.abs(v), long = a.toFixed(decimals + 40), cut = long.slice(0, decimals ? -40 : -41)
  const s = /^50*$/.test(long.slice(-40)) && +cut.slice(-1) % 2 === 0 ? cut : a.toFixed(decimals)
  return (v < 0 || Object.is(v, -0) ? '-' : '') + s
}

function weatherTexts(b: WeatherBlock, weather: Weather) {
  const m = MEASURES.find(q => q.key === b.key), v = weather[b.key]
  const ok = m !== undefined && v !== null && v !== undefined
  return { value: ok ? formatValue(v, m.decimals) : '--', unit: ok ? m.unit : '' }
}

export type WeatherShape = 'stacked' | 'three' | 'inline' | null
export function weatherShape(b: WeatherBlock, weather: Weather) {
  const { value, unit } = weatherTexts(b, weather)
  const [lw, lh] = textSize(b.label, b.font), [mw, mh] = textSize(value + unit, b.measureFont)
  const [vw, vh] = textSize(value, b.measureFont), [uw, uh] = textSize(unit, b.measureFont)
  const space = textSize(' ', b.measureFont)[0], gap = 2
  // side by side the letters stand on one baseline
  const la = getFont(b.font).ascent, ma = getFont(b.measureFont).ascent, labelDown = Math.max(ma - la, 0), measureDown = Math.max(la - ma, 0)
  const sizes = {
    stacked: [Math.max(lw, mw), lh + gap + mh],
    three: [Math.max(lw, vw, uw), lh + gap + vh + (uh > 0 ? gap + uh : 0)],
    inline: [lw + space + mw, Math.max(labelDown + lh, measureDown + mh)],
  }
  const fits = ([w, h]: number[]) => w <= b.width && h <= b.height
  const shape: WeatherShape = fits(sizes.stacked) ? 'stacked' : fits(sizes.three) ? 'three' : fits(sizes.inline) ? 'inline' : null
  return { shape, sizes, value, unit, lw, lh, mw, mh, vw, vh, uw, uh, space, gap, labelDown, measureDown }
}

/** pickIcon() in main/display/blocks/blocks.cpp */
export function pickIcon(code: number, day: boolean): keyof typeof weatherIcons {
  const from = (a: number, b: number) => code >= a && code <= b
  if (code === 0) return day ? 'sun' : 'moon'
  if (from(1, 2)) return day ? 'partlyDay' : 'partlyNight'
  if (code === 3) return 'cloud'
  if (code === 45 || code === 48) return 'fog'
  if (from(51, 57)) return 'drizzle'
  if (from(61, 67) || from(80, 82)) return 'rain'
  if (from(71, 77) || from(85, 86)) return 'snow'
  if (from(95, 99)) return 'storm'
  return 'noData'
}

export type Fit = 'ok' | 'cut' | 'hidden'
function drawBlock(plot: Plot, b: Block, weather: Weather): Fit {
  const { x, y, width: w, height: h } = b
  if (b.type === 'separator') {
    if (x + w > SIZE || y + h > SIZE) return 'hidden' // fillRect refuses it as a whole
    for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) plot(x + i, y + j, b.color)
    return 'ok'
  }
  if (b.type === 'icon') {
    const px = decodePixels(b.pixels)
    if (px.length !== w * h * 3) return 'hidden'
    for (let i = 0; i < w * h; i++) plot(x + (i % w), y + Math.floor(i / w), [px[i * 3], px[i * 3 + 1], px[i * 3 + 2]])
    return x + w > SIZE || y + h > SIZE ? 'cut' : 'ok'
  }
  if (b.type === 'weatherIcon') {
    const code = weather[b.key]
    const rows = weatherIcons[code === null || code === undefined ? 'noData' : pickIcon(Math.trunc(code), b.key === 4 || !!weather[3])]
    rows.forEach((row, j) => Array.from(row).forEach((c, i) => { if (c !== '.') plot(x + i, y + j, iconColors[c]) }))
    return x + ICON_SIZE > SIZE || y + ICON_SIZE > SIZE ? 'cut' : 'ok'
  }
  if (b.type === 'text' || b.type === 'clock') {
    let any = false
    const all = drawText((px, py, c) => { any = true; plot(px, py, c) }, x, y, w, h, b.type === 'clock' ? SAMPLE_TIME : b.text, b.font, b.color)
    return all ? 'ok' : any ? 'cut' : 'hidden'
  }
  const s = weatherShape(b, weather)
  if (!s.shape) return 'hidden'
  const inline = s.shape === 'inline'
  let ok = drawText(plot, x, inline ? y + s.labelDown : y, s.lw, s.lh, b.label, b.font, b.color)
  const vy = y + s.lh + s.gap
  if (s.shape === 'stacked') ok = drawText(plot, x, vy, s.mw, s.mh, s.value + s.unit, b.measureFont, b.measureColor) && ok
  else if (s.shape === 'three') {
    ok = drawText(plot, x, vy, s.vw, s.vh, s.value, b.measureFont, b.measureColor) && ok
    if (s.unit) ok = drawText(plot, x, vy + s.vh + s.gap, s.uw, s.uh, s.unit, b.measureFont, b.measureColor) && ok
  } else ok = drawText(plot, x + s.lw + s.space, y + s.measureDown, s.mw, s.mh, s.value + s.unit, b.measureFont, b.measureColor) && ok
  return ok ? 'ok' : 'cut'
}

export function render(blocks: Block[], weather: Weather): { frame: Uint8ClampedArray; fits: Record<string, Fit> } {
  const frame = new Uint8ClampedArray(SIZE * SIZE * 3)
  const fits: Record<string, Fit> = {}
  const plot: Plot = (x, y, c) => { if (x >= 0 && y >= 0 && x < SIZE && y < SIZE) frame.set(c, (y * SIZE + x) * 3) }
  for (const b of blocks) fits[b.id] = drawBlock(plot, b, weather)
  return { frame, fits }
}

const decoded = new Map<string, Uint8Array>()
export function decodePixels(b64: string): Uint8Array {
  const hit = decoded.get(b64)
  if (hit) return hit
  let out = new Uint8Array()
  try { out = Uint8Array.from(atob(b64), c => c.charCodeAt(0)) } catch { /* damaged: draws nothing */ }
  if (decoded.size > 60) decoded.clear()
  decoded.set(b64, out)
  return out
}
export function encodePixels(px: ArrayLike<number>): string {
  let s = ''
  for (let i = 0; i < px.length; i++) s += String.fromCharCode(px[i])
  return btoa(s)
}

/** The board refuses a block without its text, so such a block is not sent. */
export const isEmpty = (b: Block) => (b.type === 'text' && !b.text) || (b.type === 'weather' && !b.label)

/** The exact text the board gets. "Brightnes" is spelled like in layout_parser.cpp. */
export function toBoard(l: Layout): string {
  return JSON.stringify({
    system: { version: 'v1', xRes: SIZE, yRes: SIZE, Brightnes: l.brightness },
    blocks: l.blocks.filter(b => !isEmpty(b)).map(b => {
      if (b.type !== 'icon') return b
      const { src: _, ...rest } = b
      return rest
    }),
  })
}
export const byteLength = (s: string) => new TextEncoder().encode(s).length

const FONT_NAMES = Object.keys(rawFonts)
const isByte = (v: unknown, min = 0): v is number => Number.isInteger(v) && (v as number) >= min && (v as number) <= 255
const isColor = (c: unknown): c is RGB => Array.isArray(c) && c.length === 3 && c.every(v => isByte(v))
const isText = (s: unknown, max: number): s is string => typeof s === 'string' && s !== '' && byteLength(s) <= max

/** Why the board would skip this block; null when it is fine. The same checks as in layout_parser.cpp. */
export function blockProblem(b: Block): string | null {
  if (!b || typeof b !== 'object') return 'to nie jest blok w klamrach { }'
  if (!isText(b.id, 31)) return 'pole "id" musi być tekstem do 31 znaków'
  for (const k of ['x', 'y'] as const) if (!isByte(b[k])) return `pole "${k}" musi być liczbą całkowitą od 0 do 255`
  for (const k of ['width', 'height'] as const) if (!isByte(b[k], 1)) return `pole "${k}" musi być liczbą całkowitą od 1 do 255`
  const color = (k: string, v: unknown) => (isColor(v) ? null : `pole "${k}" musi mieć 3 liczby 0-255, np. [255, 200, 80]`)
  const text = (k: string, v: unknown, max: number) => (isText(v, max) ? null : `pole "${k}" musi być niepustym tekstem do ${max} znaków`)
  switch (b.type) {
    case 'text': return text('text', b.text, 127) ?? text('font', b.font, 63) ?? color('color', b.color)
    case 'separator': return color('color', b.color)
    case 'clock': return text('font', b.font, 63) ?? color('color', b.color)
    case 'icon': return typeof b.pixels === 'string' && decodePixels(b.pixels).length === b.width * b.height * 3 ? null : 'pole "pixels" nie zgadza się z rozmiarem (szerokość × wysokość × 3 bajty w base64)'
    case 'weather': return (isByte(b.key) ? null : 'pole "key" musi być numerem pomiaru') ?? text('label', b.label, 31) ?? text('font', b.font, 63)
      ?? text('measureFont', b.measureFont, 63) ?? color('color', b.color) ?? color('measureColor', b.measureColor)
    case 'weatherIcon': return b.key === 2 || b.key === 4 ? null : 'pole "key" musi być równe 2 (pogoda teraz) albo 4 (pogoda na dziś)'
    default: return 'pole "type" musi być jednym z: text, separator, icon, weather, weatherIcon, clock'
  }
}

/** Text pasted by the user: a whole layout, a list of blocks or one block. */
export function readPasted(text: string, brightness: number): { layout: Layout | null; problems: string[] } {
  let d: unknown
  try { d = JSON.parse(text.trim()) } catch (e) { return { layout: null, problems: ['To nie jest poprawny JSON. Sprawdź przecinki, cudzysłowy i klamry. ' + `(${(e as Error).message})`] } }
  const o = d as { blocks?: unknown; type?: unknown; system?: { Brightnes?: unknown } }
  const list: unknown = Array.isArray(d) ? d : o && typeof o === 'object' ? (o.type !== undefined ? [d] : o.blocks) : null
  if (!Array.isArray(list)) return { layout: null, problems: ['Brakuje listy "blocks".'] }
  const problems: string[] = [], ids = new Set(list.map(b => (b as Block)?.id)), good: Block[] = []
  list.forEach((raw, i) => {
    let b = raw as Block
    if (b && typeof b === 'object' && b.id === undefined) { b = { ...b, id: newId([...ids]) }; ids.add(b.id) }
    const p = blockProblem(b) ?? (b.width > SIZE || b.height > SIZE ? 'blok jest większy niż panel (64 × 64)' : null)
    if (p) problems.push(`Blok ${i + 1}: ${p}.`)
    else good.push(inside(b))
  })
  const br = o?.system?.Brightnes
  return { layout: fromBoard({ system: { Brightnes: isByte(br, 1) ? br : brightness }, blocks: good }), problems }
}

/** Reads a layout from the board or a file; blocks the board would skip are left out. */
export function fromBoard(data: unknown): Layout | null {
  const d = data as { system?: { Brightnes?: unknown }; blocks?: unknown }
  if (!d || !Array.isArray(d.blocks)) return null
  const seen = new Set<string>()
  const blocks = (d.blocks as Block[]).filter(b => blockProblem(b) === null).map(b => {
    const c = b.type === 'weatherIcon' ? inside(b) : { ...b }
    while (seen.has(c.id)) c.id = newId([...seen])
    seen.add(c.id)
    if ('font' in c && !FONT_NAMES.includes(c.font)) c.font = 'font5x7'
    if ('measureFont' in c && !FONT_NAMES.includes(c.measureFont)) c.measureFont = 'font5x7'
    return c
  })
  const br = d.system?.Brightnes
  return { brightness: isByte(br, 1) ? Math.min(br, 100) : 60, blocks }
}

export function newId(used: string[]): string {
  let n = 1
  while (used.includes('b' + n)) n++
  return 'b' + n
}

// ---------- helpers of the editor ----------
export const SAMPLE: Weather = { 0: 21, 1: 48, 2: 2, 3: 1, 4: 3, 5: 30, 6: 4, 7: 19, 8: 1013, 9: 4, 10: 40, 11: 0.2, 12: 24, 13: 12, 14: 1.5, 15: 0 }
const WIDEST: Weather = { 0: -25, 1: 100, 2: 99, 3: 1, 4: 99, 5: 100, 6: 11, 7: -25, 8: 1040, 9: 25, 10: 100, 11: 12.5, 12: -25, 13: -25, 14: 45.5, 15: 25.5 }

export const SAMPLE_TIME = '12:34'
/** The widest hour (or "--:--") in this font, so the clock does not vanish at 20:00. */
export const clockSize = (font: FontName): [number, number] =>
  [Math.max(...Array.from('0123456789-', d => textSize(`${d}${d}:${d}${d}`, font)[0])), getFont(font).height]

/** Weather is checked with the widest value too, so it does not vanish on a frosty day. */
export function fitOf(b: Block): Fit {
  const now = render([b], SAMPLE).fits[b.id]
  if (b.type === 'clock') { const [w, h] = clockSize(b.font); return now === 'ok' && (w > b.width || h > b.height) ? 'cut' : now }
  if (b.type !== 'weather' || now !== 'ok') return now
  return render([b], WIDEST).fits[b.id]
}

export const clamp = (v: number, lo: number, hi: number) => Math.max(lo, Math.min(hi, v))
export function inside<T extends Block>(b: T): T {
  const own = b.type === 'weatherIcon' ? ICON_SIZE : 0 // the panel draws it in one size only
  const width = own || clamp(Math.round(b.width), 1, SIZE), height = own || clamp(Math.round(b.height), 1, SIZE)
  return { ...b, width, height, x: clamp(Math.round(b.x), 0, SIZE - width), y: clamp(Math.round(b.y), 0, SIZE - height) }
}

/** The smallest box in which the whole content shows; null when no box can help. */
export function fitted(b: Block, keep?: WeatherShape): Block | null {
  const sizes: number[][] = []
  if (b.type === 'text') {
    const f = getFont(b.font)
    const [w] = textSize(b.text, b.font)
    if (w <= SIZE && !b.text.includes('\n')) sizes.push([w, f.height])
    for (let h = f.height; h <= SIZE; h += f.height) sizes.push([Math.max(b.width, 1), h])
    for (let h = f.height; h <= SIZE; h += f.height) sizes.push([SIZE, h])
  } else if (b.type === 'clock') sizes.push(clockSize(b.font))
  else if (b.type === 'weather') {
    const s = weatherShape(b, WIDEST).sizes
    if ((keep ?? (b.height < s.stacked[1] ? 'inline' : 'stacked')) === 'inline') sizes.push(s.inline, s.stacked, s.three)
    else sizes.push(s.stacked, s.three, s.inline)
  }
  for (const [width, height] of sizes) {
    if (width > SIZE || height > SIZE) continue
    const c = inside({ ...b, width, height })
    if (fitOf(c) === 'ok') return c
  }
  return null
}

/** Changes the content; the box grows by itself when what used to fit no longer does. */
export function editContent(b: Block, patch: Partial<Block>): Block {
  const next = { ...b, ...patch } as Block
  if (isEmpty(next) || fitOf(next) === 'ok') return next
  return isEmpty(b) || fitOf(b) === 'ok' ? fitted(next, b.type === 'weather' ? shapeOf(b) : null) ?? next : next
}

export const shapeOf = (b: WeatherBlock): WeatherShape => weatherShape(b, WIDEST).shape

/** The value under the label or beside it. The panel decides by the size of the box, so this sets the size (and smaller letters when needed, the label first). */
export function arrange(b: WeatherBlock, shape: 'stacked' | 'inline'): WeatherBlock | null {
  const order: FontName[] = ['fontRainyHearts', 'font6x12', 'font5x7', 'font4x6']
  const smaller = (f: FontName) => order.slice(order.indexOf(f))
  const tries = smaller(b.measureFont).flatMap((measureFont, i) => smaller(b.font).map((font, j) => ({ b: { ...b, font, measureFont }, cost: i * 1.1 + j })))
  for (const t of tries.sort((p, q) => p.cost - q.cost)) {
    const [width, height] = weatherShape(t.b, WIDEST).sizes[shape]
    if (width <= SIZE && height <= SIZE) return inside({ ...t.b, width, height })
  }
  return null
}

export function limitBytes(s: string, max: number): string {
  const chars = Array.from(s)
  while (byteLength(chars.join('')) > max) chars.pop()
  return chars.join('')
}

/** First free place that is big enough, otherwise the middle. */
export function findPlace(blocks: Block[], width: number, height: number): { x: number; y: number } {
  const free = (x: number, y: number) => blocks.every(b => x >= b.x + b.width || b.x >= x + width || y >= b.y + b.height || b.y >= y + height)
  for (let y = 0; y + height <= SIZE; y++) {
    const mid = Math.floor((SIZE - width) / 2)
    if (free(mid, y)) return { x: mid, y }
    for (let x = 0; x + width <= SIZE; x++) if (free(x, y)) return { x, y }
  }
  return { x: Math.floor((SIZE - width) / 2), y: Math.floor((SIZE - height) / 2) }
}
