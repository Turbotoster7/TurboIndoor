// Built-in pictures are drawn by formula, so they are sharp in every size.
import { decodePixels, encodePixels, type IconBlock, type RGB } from './engine'

type Draw = (u: number, v: number) => RGB | null // u, v: -1..1 from the centre
const Y: RGB = [255, 190, 40], W: RGB = [215, 225, 235], B: RGB = [70, 150, 255], R: RGB = [255, 50, 70]
const circle = (u: number, v: number, x: number, y: number, r: number) => (u - x) ** 2 + (v - y) ** 2 <= r * r
const cloud = (u: number, v: number) =>
  circle(u, v, -0.45, 0.1, 0.42) || circle(u, v, 0.1, -0.2, 0.52) || circle(u, v, 0.58, 0.14, 0.36) || (Math.abs(u) < 0.6 && v > 0 && v < 0.5)
const polygon = (points: number[][]) => (u: number, v: number) => {
  let hit = false
  for (let i = 0, j = points.length - 1; i < points.length; j = i++) {
    const [xi, yi] = points[i], [xj, yj] = points[j]
    if (yi > v !== yj > v && u < ((xj - xi) * (v - yi)) / (yj - yi) + xi) hit = !hit
  }
  return hit
}
const star = polygon(Array.from({ length: 10 }, (_, i) => {
  const r = i % 2 ? 0.45 : 1.05, a = (i * Math.PI) / 5 - Math.PI / 2
  return [r * Math.cos(a), r * Math.sin(a) + 0.08]
}))
const bolt = polygon([[0.2, -1], [-0.55, 0.15], [-0.05, 0.15], [-0.25, 1], [0.55, -0.25], [0.05, -0.25], [0.45, -1]])
const roof = polygon([[0, -0.95], [1.05, 0.05], [-1.05, 0.05]])
const under = (u: number, v: number) => cloud(u, (v + 0.3) * 1.15)

export const PICTURES: { name: string; label: string; draw: Draw }[] = [
  { name: 'sun', label: 'Słońce', draw: (u, v) => {
    const r = Math.hypot(u, v), a = Math.abs((((Math.atan2(v, u) * 4) / Math.PI + 8.5) % 1) - 0.5)
    return r < 0.52 ? Y : r > 0.68 && r < 1.02 && a * r < 0.17 ? Y : null
  } },
  { name: 'cloud', label: 'Chmura', draw: (u, v) => (cloud(u, v) ? W : null) },
  { name: 'rain', label: 'Deszcz', draw: (u, v) => under(u, v) ? W : v > 0.4 && v < 0.95 && Math.abs((((u + v * 0.5) * 1.9 + 9.5) % 1) - 0.5) < 0.19 && Math.abs(u) < 0.75 ? B : null },
  { name: 'snow', label: 'Śnieg', draw: (u, v) => {
    const r = Math.hypot(u, v), a = Math.atan2(v, u), s = Math.abs((((a * 3) / Math.PI + 9.5) % 1) - 0.5) * r
    return r < 1 && s < 0.12 ? [170, 220, 255] : null
  } },
  { name: 'moon', label: 'Księżyc', draw: (u, v) => circle(u, v, 0, 0, 0.92) && !circle(u, v, 0.42, -0.25, 0.75) ? [255, 225, 140] : null },
  { name: 'bolt', label: 'Burza', draw: (u, v) => (bolt(u, v) ? Y : null) },
  { name: 'heart', label: 'Serce', draw: (u, v) => {
    const x = u * 1.18, y = -v * 1.15 + 0.12
    return (x * x + y * y - 1) ** 3 - x * x * y ** 3 <= 0 ? R : null
  } },
  { name: 'star', label: 'Gwiazda', draw: (u, v) => (star(u, v) ? Y : null) },
  { name: 'home', label: 'Dom', draw: (u, v) =>
    roof(u, v) ? [255, 100, 60] : Math.abs(u) < 0.72 && v >= 0.05 && v < 0.95 ? (Math.abs(u) < 0.2 && v > 0.4 ? [120, 60, 20] : W) : null },
]

export function drawPicture(name: string, w: number, h: number): string {
  const p = PICTURES.find(q => q.name === name) ?? PICTURES[0]
  const px = new Uint8Array(w * h * 3)
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const c = p.draw(((x + 0.5) / w) * 2 - 1, ((y + 0.5) / h) * 2 - 1)
    if (c) px.set(c, (y * w + x) * 3)
  }
  return encodePixels(px)
}

/** Average of the covered source pixels: a photo scaled down stays readable. */
function resample(src: ArrayLike<number>, sw: number, sh: number, w: number, h: number): string {
  const out = new Uint8Array(w * h * 3)
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const x0 = Math.floor((x * sw) / w), x1 = Math.max(x0 + 1, Math.floor(((x + 1) * sw) / w))
    const y0 = Math.floor((y * sh) / h), y1 = Math.max(y0 + 1, Math.floor(((y + 1) * sh) / h))
    for (let c = 0; c < 3; c++) {
      let sum = 0
      for (let j = y0; j < y1; j++) for (let i = x0; i < x1; i++) sum += src[(j * sw + i) * 3 + c]
      out[(y * w + x) * 3 + c] = Math.round(sum / ((x1 - x0) * (y1 - y0)))
    }
  }
  return encodePixels(out)
}

/** src: "pic:sun" or "px:<w>:<h>:<base64>" */
export function resizeIcon(b: IconBlock, w: number, h: number): IconBlock {
  const src = b.src ?? `px:${b.width}:${b.height}:${b.pixels}`
  if (src.startsWith('pic:')) return { ...b, src, width: w, height: h, pixels: drawPicture(src.slice(4), w, h) }
  const [, sw, sh, data] = src.split(':')
  return { ...b, src, width: w, height: h, pixels: resample(decodePixels(data), +sw, +sh, w, h) }
}

/** Keeps the proportions; `side` is the longer edge. */
export function iconOfSide(b: IconBlock, side: number): IconBlock {
  const [w, h] = b.src?.startsWith('px:') ? b.src.split(':').slice(1, 3).map(Number) : b.src ? [1, 1] : [b.width, b.height]
  const q = side / Math.max(w, h)
  return resizeIcon(b, Math.max(1, Math.round(w * q)), Math.max(1, Math.round(h * q)))
}

/**
 * PNG, JPG... to a source for the icon. Transparent = LED off. An image up to 64 px goes in 1:1
 * (pixel art stays sharp), a bigger one is averaged down. `side`: the size to start with.
 */
export async function readImage(file: Blob): Promise<{ src: string; side: number }> {
  let img: ImageBitmap | HTMLImageElement, url = ''
  try { img = await createImageBitmap(file) } catch { // e.g. SVG
    url = URL.createObjectURL(file)
    img = new Image()
    img.src = url
    try { await img.decode() } catch (e) { URL.revokeObjectURL(url); throw e }
  }
  const iw = img.width, ih = img.height, big = Math.max(iw, ih)
  if (!big) throw new Error('empty image')
  // first to at most 512 px by the browser, then an exact average to 64
  const q = big > 512 ? 512 / big : 1, cw = Math.max(1, Math.round(iw * q)), ch = Math.max(1, Math.round(ih * q))
  const c = document.createElement('canvas')
  c.width = cw
  c.height = ch
  const g = c.getContext('2d')!
  g.fillStyle = '#000'
  g.fillRect(0, 0, cw, ch)
  g.imageSmoothingQuality = 'high'
  g.drawImage(img, 0, 0, cw, ch)
  if (url) URL.revokeObjectURL(url)
  const d = g.getImageData(0, 0, cw, ch).data
  const px = new Uint8Array(cw * ch * 3)
  for (let i = 0; i < cw * ch; i++) px.set([d[i * 4], d[i * 4 + 1], d[i * 4 + 2]], i * 3)
  const s = Math.min(1, 64 / Math.max(cw, ch)), w = Math.max(1, Math.round(cw * s)), h = Math.max(1, Math.round(ch * s))
  return { src: `px:${w}:${h}:${resample(px, cw, ch, w, h)}`, side: big <= 24 ? big : 20 }
}
