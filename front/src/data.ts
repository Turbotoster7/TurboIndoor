import type { Block, FontName, RGB } from './engine'
import { drawPicture } from './pictures'

export const FONTS: { name: FontName; label: string }[] = [
  { name: 'font4x6', label: 'Malutka' }, { name: 'font5x7', label: 'Mała' },
  { name: 'font6x12', label: 'Średnia' }, { name: 'fontRainyHearts', label: 'Ozdobna' },
]
export const COLORS: { rgb: RGB; label: string }[] = [
  { rgb: [255, 255, 255], label: 'Biały' }, { rgb: [150, 150, 150], label: 'Szary' }, { rgb: [255, 200, 80], label: 'Ciepły żółty' },
  { rgb: [255, 120, 20], label: 'Pomarańczowy' }, { rgb: [255, 40, 40], label: 'Czerwony' }, { rgb: [255, 70, 150], label: 'Różowy' },
  { rgb: [180, 90, 255], label: 'Fioletowy' }, { rgb: [60, 110, 255], label: 'Niebieski' }, { rgb: [90, 210, 230], label: 'Błękitny' },
  { rgb: [40, 210, 130], label: 'Zielony' }, { rgb: [170, 230, 60], label: 'Limonkowy' }, { rgb: [60, 60, 60], label: 'Przygaszony' },
]
const CODE = 'Panel pokaże samą liczbę, np. 3 to pochmurno, 61 to deszcz.'
export const MEASURE_NAMES: { key: number; day?: boolean; icon: string; label: string; short: string; note?: string }[] = [
  { key: 0, icon: 'w0', label: 'Temperatura', short: 'Temp.' }, { key: 7, icon: 'w0', label: 'Temperatura odczuwalna', short: 'Odczuw.' },
  { key: 8, icon: 'w8', label: 'Ciśnienie', short: 'Ciśn.' }, { key: 1, icon: 'w1', label: 'Wilgotność', short: 'Wilg.' },
  { key: 9, icon: 'w9', label: 'Wiatr', short: 'Wiatr' }, { key: 10, icon: 'weather', label: 'Zachmurzenie', short: 'Chmury' },
  { key: 11, icon: 'w5', label: 'Opad', short: 'Opad' }, { key: 2, icon: 'weather', label: 'Kod pogody', short: 'Kod', note: CODE },
  { key: 3, icon: 'w6', label: 'Dzień czy noc', short: 'Dzień', note: 'Panel pokaże 1 w dzień i 0 w nocy.' },
  { key: 12, day: true, icon: 'w0', label: 'Najwyższa temperatura', short: 'Maks.' }, { key: 13, day: true, icon: 'w0', label: 'Najniższa temperatura', short: 'Min.' },
  { key: 5, day: true, icon: 'w5', label: 'Szansa na deszcz', short: 'Deszcz' }, { key: 14, day: true, icon: 'w5', label: 'Suma opadów', short: 'Opady' },
  { key: 15, day: true, icon: 'snow', label: 'Śnieg', short: 'Śnieg' }, { key: 6, day: true, icon: 'w6', label: 'Najwyższy indeks UV', short: 'UV max' },
  { key: 4, day: true, icon: 'weather', label: 'Kod pogody', short: 'Dziś', note: CODE },
]

const CYAN: RGB = [90, 210, 230], WARM: RGB = [255, 200, 80], GREY: RGB = [150, 150, 150], DIM: RGB = [60, 60, 60], WHITE: RGB = [255, 255, 255]
const w = (id: string, key: number, label: string, x: number, y: number, width: number, height: number, measureColor: RGB): Block =>
  ({ type: 'weather', id, key, label, x, y, width, height, font: 'font5x7', measureFont: 'font6x12', color: GREY, measureColor })
const line = (id: string, x: number, y: number, width: number): Block => ({ type: 'separator', id, x, y, width, height: 1, color: DIM })
const pic = (id: string, name: string, x: number, y: number): Block =>
  ({ type: 'icon', id, x, y, width: 16, height: 16, pixels: drawPicture(name, 16, 16), src: 'pic:' + name })
const now = (id: string, x: number, y: number): Block => ({ type: 'weatherIcon', id, key: 2, x, y, width: 16, height: 16 })
const text = (id: string, t: string, font: FontName, x: number, y: number, width: number, height: number, color: RGB): Block =>
  ({ type: 'text', id, text: t, font, x, y, width, height, color })

export const TEMPLATES: { name: string; blocks: Block[] }[] = [
  { name: 'Pogoda', blocks: [
    w('b1', 0, 'Na dworze', 1, 1, 46, 21, WARM), now('b2', 47, 3), line('b3', 1, 24, 62),
    w('b4', 1, 'Wilg.', 1, 26, 29, 21, CYAN), w('b5', 5, 'Deszcz', 33, 26, 31, 21, CYAN), line('b6', 1, 49, 62), w('b7', 6, 'UV max', 1, 51, 62, 12, WARM)] },
  { name: 'Przed wyjściem', blocks: [
    w('b1', 5, 'Parasol?', 1, 1, 44, 21, CYAN), pic('b2', 'rain', 47, 3), line('b3', 1, 24, 62),
    w('b4', 0, 'Na dworze', 1, 26, 62, 21, WARM), line('b5', 1, 49, 62), text('b6', 'Masz klucze?', 'font5x7', 2, 54, 60, 7, WHITE)] },
  { name: 'Miłego dnia', blocks: [
    text('b1', 'Miłego', 'font6x12', 14, 6, 36, 12, WARM), text('b2', 'dnia!', 'font6x12', 17, 20, 30, 12, WHITE), pic('b3', 'heart', 24, 40)] },
  { name: 'Spokojny', blocks: [pic('b1', 'moon', 24, 8), w('b2', 0, 'Teraz', 19, 32, 26, 21, WARM)] },
]

// name, latitude, longitude
export const CITIES: [string, number, number][] = [
  ['Warszawa', 52.23, 21.01], ['Kraków', 50.06, 19.94], ['Łódź', 51.76, 19.46], ['Wrocław', 51.11, 17.04], ['Poznań', 52.41, 16.93],
  ['Gdańsk', 54.35, 18.65], ['Szczecin', 53.43, 14.55], ['Bydgoszcz', 53.12, 18.01], ['Lublin', 51.25, 22.57], ['Białystok', 53.13, 23.16],
  ['Katowice', 50.26, 19.02], ['Gdynia', 54.52, 18.53], ['Częstochowa', 50.81, 19.12], ['Radom', 51.40, 21.15], ['Toruń', 53.01, 18.60],
  ['Sosnowiec', 50.29, 19.10], ['Rzeszów', 50.04, 22.00], ['Kielce', 50.87, 20.63], ['Gliwice', 50.29, 18.67], ['Olsztyn', 53.78, 20.48],
  ['Bielsko-Biała', 49.82, 19.04], ['Zabrze', 50.32, 18.79], ['Bytom', 50.35, 18.92], ['Rybnik', 50.10, 18.54], ['Zielona Góra', 51.94, 15.51],
  ['Tychy', 50.14, 18.97], ['Opole', 50.67, 17.92], ['Gorzów Wielkopolski', 52.73, 15.24], ['Elbląg', 54.16, 19.40], ['Płock', 52.55, 19.71],
  ['Wałbrzych', 50.78, 16.28], ['Włocławek', 52.65, 19.07], ['Tarnów', 50.01, 20.99], ['Koszalin', 54.19, 16.18], ['Kalisz', 51.76, 18.09],
  ['Legnica', 51.21, 16.16], ['Słupsk', 54.46, 17.03], ['Jelenia Góra', 50.90, 15.73], ['Nowy Sącz', 49.62, 20.70], ['Siedlce', 52.17, 22.29],
  ['Konin', 52.22, 18.25], ['Piła', 53.15, 16.74], ['Suwałki', 54.10, 22.93], ['Zamość', 50.72, 23.25], ['Przemyśl', 49.78, 22.77],
  ['Chełm', 51.14, 23.47], ['Łomża', 53.18, 22.06], ['Ełk', 53.83, 22.36], ['Zakopane', 49.30, 19.95], ['Kołobrzeg', 54.18, 15.58],
  ['Leszno', 51.84, 16.57], ['Berlin', 52.52, 13.41], ['Praga', 50.08, 14.44], ['Wiedeń', 48.21, 16.37], ['Londyn', 51.51, -0.13], ['Dublin', 53.35, -6.26],
  ['Paryż', 48.86, 2.35], ['Amsterdam', 52.37, 4.90], ['Oslo', 59.91, 10.75], ['Sztokholm', 59.33, 18.07], ['Rzym', 41.90, 12.50], ['Madryt', 40.42, -3.70],
]
export const plain = (s: string) => s.toLowerCase().replace(/ł/g, 'l').normalize('NFD').replace(/[\u0300-\u036f]/g, '')
