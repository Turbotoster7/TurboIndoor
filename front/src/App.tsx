import { useCallback, useEffect, useLayoutEffect, useMemo, useRef, useState } from 'react'
import { board, demo, Rejected, type Api, type Status } from './api'
import { MEASURE_NAMES, TEMPLATES } from './data'
import { arrange, byteLength, clockSize, editContent, findPlace, fromBoard, ICON_SIZE, inside, MAX_BYTES, newId, SIZE, toBoard, type Block, type IconBlock } from './engine'
import Panel from './Panel'
import { drawPicture, iconOfSide, readImage } from './pictures'
import { JsonWindow, MeasureWindow } from './Windows'
import Props, { NAMES, PixelEditor, nameOf, problemOf, type Tab } from './Props'
import { City, Wifi } from './Setup'
import { EMPTY, linkWithWork, load, save, useHistory } from './store'
import { Btn, Dialog, Hold, Icon, Mini } from './ui'

type Conn = 'checking' | 'ok' | 'lost' | 'none' | 'demo'
type Modal = null | 'help' | 'nopanel' | 'needpanel' | 'light' | 'full' | 'settings' | 'wifi' | 'city' | 'device' | 'json' | 'newweather'
type Toast = { text: string; action?: string; run?: () => void }
const first = load()

function useSize() {
  const read = () => ({ w: innerWidth, full: innerHeight, h: Math.round((visualViewport?.height ?? innerHeight) * (visualViewport?.scale ?? 1)), top: (visualViewport?.scale ?? 1) > 1.01 ? 0 : Math.round(visualViewport?.offsetTop ?? 0) })
  const [s, set] = useState(read)
  useEffect(() => {
    const f = () => set(read())
    addEventListener('resize', f); visualViewport?.addEventListener('resize', f); visualViewport?.addEventListener('scroll', f)
    return () => { removeEventListener('resize', f); visualViewport?.removeEventListener('resize', f); visualViewport?.removeEventListener('scroll', f) }
  }, [])
  return s
}

export default function App() {
  const steps = useHistory(first.layout), { layout, canUndo, canRedo } = steps
  const [toast, setToast] = useState<Toast | null>(null)
  // a "Cofnij" in the message is about the last step only, so any new step takes it away
  const old = useCallback(() => setToast(t => (t?.action === 'Cofnij' ? null : t)), [])
  const change = useCallback<typeof steps.change>((n, k) => { old(); steps.change(n, k) }, [steps.change])
  const undo = useCallback(() => { old(); steps.undo() }, [steps.undo]), redo = useCallback(() => { old(); steps.redo() }, [steps.redo])
  const [selected, select] = useState<string | null>(null)
  const [sent, setSent] = useState(first.sent), [city, setCity] = useState(first.city), [started, setStarted] = useState(first.started)
  const [conn, setConn] = useState<Conn>('checking'), [status, setStatus] = useState<Status | null>(null)
  const [modal, setModal] = useState<Modal>(null), [step, setStep] = useState(0)
  const [sending, setSending] = useState<'' | 'busy' | 'failed' | 'done'>(''), [celebrate, setCelebrate] = useState(0)
  const [note, setNote] = useState(''), [drawing, setDrawing] = useState<string | null>(null), [announce, setAnnounce] = useState('')
  const [dock, setDock] = useState<'add' | 'layers' | 'templates'>('add'), [tab, setTab] = useState<Tab>('content')
  const api: Api = conn === 'demo' ? demo : board
  const { w, h, full, top } = useSize()
  // the keyboard must not change the mode, so this looks at the full height
  const mode = w >= 1000 ? 'wide' : w >= 700 && full > w ? 'tablet' : w > full && full < 560 ? 'side' : w >= 700 ? 'tablet' : 'phone'
  const typing = mode === 'phone' && h < full - 120
  const pitch = Math.max(3, Math.min(14, Math.floor(mode === 'wide' ? Math.min((w - 252 - 348 - 36) / 68, (h - 64 - 72) / 68)
    : mode === 'tablet' ? Math.min((w - 232 - 48) / 68, (h * 0.58 - 64) / 68)
      : mode === 'side' ? Math.min((h - 56 - 12) / 68, (w * 0.5) / 68) : Math.min((w - 12) / 68, (h - (typing ? 130 : 240)) / 68))))

  const sel = layout.blocks.find(b => b.id === selected) ?? null
  const json = useMemo(() => toBoard(layout), [layout])
  const used = Math.round((byteLength(json) / MAX_BYTES) * 100), tooBig = byteLength(json) > MAX_BYTES
  const dirty = json !== sent
  const say = useCallback((t: Toast) => { setToast(t); setAnnounce(t.text) }, [])
  useEffect(() => { if (!toast) return; const t = setTimeout(() => setToast(null), 6000); return () => clearTimeout(t) }, [toast])
  useEffect(() => { setSending(s => (s === 'busy' ? s : '')) }, [json])

  const real = useRef({ city: first.city, started: first.started }) // what was really set, the trial does not count
  if (conn !== 'demo') real.current = { city, started }
  const work = { layout, sent, ...real.current }
  useEffect(() => { if (!save(work)) say({ text: 'Ta przeglądarka nie zapisuje zmian. Wyślij układ przed zamknięciem strony.' }) }, [layout, sent, city, started])

  // ---------- connection ----------
  const live = useRef({ layout, sent })
  live.current = { layout, sent }
  const meet = useCallback(async () => { // the board answered for the first time
    let data: unknown
    try { data = await board.getLayout() } catch { return } // no answer: leave things as they are
    const l = fromBoard(data)
    if (!l) return setSent(null)
    const theirs = toBoard(l), mine = live.current
    setSent(theirs)
    if (toBoard(mine.layout) === theirs) return
    if (!mine.layout.blocks.length || toBoard(mine.layout) === mine.sent) change(l) // nothing unsent here
    else say({ text: 'Przywrócono niewysłane zmiany.', action: 'Pokaż układ z panelu', run: () => { change(l); select(null) } })
  }, [change, say])
  const check = useCallback(async () => {
    try { const s = await board.status(); setStatus(s); setConn(c => { if (c === 'lost') say({ text: 'Panel znów odpowiada.' }); return 'ok' }); return s } catch { return null }
  }, [say])
  const look = useCallback(async () => {
    setCity(real.current.city); setStarted(real.current.started); setStep(0)
    setConn('checking'); setModal(null)
    const s = await check()
    if (s) await meet(); else { setConn('none'); setModal('nopanel') }
  }, [check, meet])
  useEffect(() => { if (new URLSearchParams(location.search).has('demo')) tryDemo(); else look() }, [])
  useEffect(() => {
    if ((conn !== 'ok' && conn !== 'lost') || modal === 'wifi' || (!started && step === 1)) return
    let fails = 0
    const t = setInterval(async () => { if (document.hidden) return; if (await check()) fails = 0; else if (++fails >= 3) setConn('lost') }, 5000)
    return () => clearInterval(t)
  }, [conn, modal, started, step, check])
  const tryDemo = () => { setConn('demo'); setModal(null); demo.status().then(setStatus) }

  useEffect(() => setNote(''), [modal])

  // Back button of the phone closes the settings.
  const screen = modal === 'settings' || modal === 'wifi' || modal === 'city' || modal === 'device'
  useEffect(() => {
    if (!screen) return
    history.pushState({ screen: 1 }, '')
    const back = () => setModal(null)
    addEventListener('popstate', back)
    return () => { removeEventListener('popstate', back); if (history.state?.screen) history.back() }
  }, [screen])

  // ---------- editing ----------
  const put = useCallback((b: Block, key = '') => change(l => ({ ...l, blocks: l.blocks.map(o => (o.id === b.id ? b : o)) }), key), [change])
  const weatherSize = (key: number, label: string): [number, number] => {
    const b = arrange({ type: 'weather', id: 'w', x: 0, y: 0, width: 1, height: 1, key, label, font: 'font5x7', measureFont: 'font6x12', color: [0, 0, 0], measureColor: [0, 0, 0] }, 'stacked')
    return b ? [b.width, b.height] : [SIZE, 21]
  }
  const pickMeasure = (key: number) => {
    if (sel?.type !== 'weather') return
    const m = MEASURE_NAMES.find(q => q.key === key)!, own = sel.label && !MEASURE_NAMES.some(q => q.short === sel.label)
    put(editContent(sel, { key, ...(own ? {} : { label: m.short }) }))
  }
  const add = (type: Block['type'], key = 0) => {
    const id = newId(layout.blocks.map(b => b.id)), m = MEASURE_NAMES.find(q => q.key === key)!
    const make = (width: number, height: number) => ({ id, width, height, ...findPlace(layout.blocks, width, height) })
    const lay = (q: Block) => layout.blocks.some(o => q.x < o.x + o.width && o.x < q.x + q.width && q.y < o.y + o.height && o.y < q.y + q.height)
    const b: Block = type === 'text' ? { type, ...make(30, 12), text: 'Tekst', font: 'font6x12', color: [255, 255, 255] }
      : type === 'separator' ? { type, ...make(SIZE, 1), color: [150, 150, 150] }
        : type === 'icon' ? { type, ...make(16, 16), pixels: drawPicture('sun', 16, 16), src: 'pic:sun' }
          : type === 'weatherIcon' ? { type, ...make(ICON_SIZE, ICON_SIZE), key }
          : type === 'clock' ? { type, ...make(...clockSize('font6x12')), font: 'font6x12', color: [255, 255, 255] }
          : { type, ...make(...weatherSize(key, m.short)), key, label: m.short, font: 'font5x7', measureFont: 'font6x12', color: [150, 150, 150], measureColor: [255, 200, 80] }
    change(l => ({ ...l, blocks: [...l.blocks, b] }))
    select(id); setTab('content'); setAnnounce(`Dodano: ${NAMES[type]}`)
    if (lay(b)) say({ text: 'Brak wolnego miejsca, więc nowy blok leży na innych. Przesuń go albo usuń któryś.' })
  }
  const pickFile = useRef<HTMLInputElement>(null)
  const addImage = async (file: Blob) => {
    try {
      const { src, side } = await readImage(file)
      change(l => {
        const b = iconOfSide({ type: 'icon', id: newId(l.blocks.map(q => q.id)), x: 0, y: 0, width: 1, height: 1, pixels: '', src }, side)
        const placed = { ...b, ...findPlace(l.blocks, b.width, b.height) }
        return { ...l, blocks: [...l.blocks, placed] }
      })
      select(newId(live.current.layout.blocks.map(q => q.id))); setTab('content'); setAnnounce('Dodano obrazek')
    } catch { say({ text: 'Nie da się otworzyć tego pliku. Wybierz obrazek PNG albo JPG.' }) }
  }
  const replaceImage = async (id: string, file: Blob) => {
    try {
      const { src, side } = await readImage(file) // meanwhile the block may have moved, so it is read again below
      change(l => ({ ...l, blocks: l.blocks.map(o => (o.id === id && o.type === 'icon' ? inside(iconOfSide({ ...o, src }, side)) : o)) }))
    } catch { say({ text: 'Nie da się otworzyć tego pliku. Wybierz obrazek PNG albo JPG.' }) }
  }
  const remove = () => {
    if (!sel) return
    change(l => ({ ...l, blocks: l.blocks.filter(b => b.id !== sel.id) }))
    select(null)
    say({ text: 'Usunięto blok.', action: 'Cofnij', run: undo })
  }
  const copy = () => {
    if (!sel) return
    const b = inside({ ...sel, id: newId(layout.blocks.map(q => q.id)), x: sel.x + 2, y: sel.y + 2 })
    change(l => ({ ...l, blocks: [...l.blocks, b] })); select(b.id); setAnnounce('Zduplikowano blok')
  }
  const order = (d: 1 | -1) => { // past the nearest block that really overlaps, so something visible happens
    if (!sel) return
    const all = layout.blocks, i = all.indexOf(sel)
    let j = i + d
    while (all[j] && !(sel.x < all[j].x + all[j].width && all[j].x < sel.x + sel.width && sel.y < all[j].y + all[j].height && all[j].y < sel.y + sel.height)) j += d
    if (!all[j]) return say({ text: d > 0 ? 'Nic nie zasłania tego bloku.' : 'Pod tym blokiem nic nie leży.' })
    const blocks = all.filter(b => b !== sel)
    blocks.splice(j, 0, sel)
    change(l => ({ ...l, blocks })); setAnnounce('Zmieniono kolejność')
  }
  const useTemplate = (blocks: Block[], name: string) => {
    const had = layout.blocks.length > 0
    change(l => ({ ...l, blocks })); select(null)
    if (had) say({ text: `Wczytano szablon „${name}”.`, action: 'Cofnij', run: undo })
  }
  useEffect(() => {
    const f = (e: KeyboardEvent) => {
      const t = e.target as HTMLElement
      if (t.closest('input,textarea,select,dialog') || document.querySelector('dialog[open]')) return
      const k = e.key.toLowerCase()
      if ((e.ctrlKey || e.metaKey) && k === 'z') { e.preventDefault(); e.shiftKey ? redo() : undo(); return }
      if ((e.ctrlKey || e.metaKey) && k === 'y') { e.preventDefault(); redo(); return }
      if (!sel) return
      const n = e.shiftKey ? 8 : 1
      const d = { arrowleft: [-n, 0], arrowright: [n, 0], arrowup: [0, -n], arrowdown: [0, n] }[k]
      if (d) { e.preventDefault(); put(inside({ ...sel, x: sel.x + d[0], y: sel.y + d[1] }), 'nudge' + sel.id) }
      else if (k === 'delete' || k === 'backspace') { e.preventDefault(); remove() } else if (k === 'escape') select(null)
    }
    addEventListener('keydown', f)
    return () => removeEventListener('keydown', f)
  })

  // ---------- sending ----------
  const heavy = layout.blocks.filter((b): b is IconBlock => b.type === 'icon').sort((a, b) => b.width * b.height - a.width * a.height)[0]
  const send = async () => {
    if (conn === 'demo') return setModal('needpanel')
    if (conn !== 'ok') return setModal('help')
    if (tooBig) return setModal('full')
    setSending('busy')
    const text = json
    try {
      await board.sendLayout(text)
      setSent(text); setSending('done'); select(null); setCelebrate(n => n + 1); setAnnounce('Panel pokazuje nowy układ')
      setTimeout(() => setSending(s => (s === 'done' ? '' : s)), 2200)
    } catch (e) {
      setSending('failed')
      say({ text: e instanceof Rejected ? 'Panel nie przyjął układu. Twój projekt jest bezpieczny.' : 'Nie udało się wysłać. Panel pokazuje poprzedni układ.' })
    }
  }
  const sendText = sending === 'busy' ? 'Wysyłam…' : sending === 'done' ? 'Wysłano' : sending === 'failed' ? 'Ponów' : !dirty ? 'Aktualne' : 'Wyślij'
  const connText = { checking: 'Szukam…', ok: 'Połączono', lost: 'Brak połączenia', none: 'Brak panelu', demo: 'Tryb próbny' }[conn]
  const hasWifi = !!status?.connected, missing = [!hasWifi && 'Wi-Fi', !city && 'miejsce dla pogody'].filter(Boolean) as string[]

  // ---------- pieces ----------
  const palette = <div className="palette">
    <button type="button" onClick={() => setModal('newweather')}><Icon name="weather" /><b>Pogoda</b></button>
    <button type="button" onClick={() => add('clock')}><Icon name="clock" /><b>Zegar</b></button>
    <button type="button" onClick={() => add('text')}><Icon name="text" /><b>Tekst</b></button>
    <button type="button" onClick={() => add('icon')}><Icon name="icon" /><b>Ikona</b></button>
    <button type="button" onClick={() => pickFile.current!.click()}><Icon name="upload" /><b>Wgraj PNG</b></button>
    <button type="button" onClick={() => add('separator')}><Icon name="separator" /><b>Linia</b></button>
  </div>
  const templates = <><Btn className="paste" icon="code" onClick={() => setModal('json')}>Wklej własny JSON</Btn><div className="templates">{TEMPLATES.map(t =>
    <button key={t.name} type="button" onClick={() => useTemplate(t.blocks, t.name)}><Mini blocks={t.blocks} scale={mode === 'phone' || mode === 'side' ? 1.5 : 2} /><b>{t.name}</b></button>)}</div></>
  const layers = <>
    <ul className="list layers">{[...layout.blocks].reverse().map(b => {
      const p = problemOf(b)
      return <li key={b.id}><button type="button" aria-pressed={b.id === selected} onClick={() => select(b.id === selected ? null : b.id)}>
        <Icon name={b.type === 'weather' ? MEASURE_NAMES.find(m => m.key === b.key)?.icon ?? 'weather' : b.type === 'weatherIcon' ? 'weather' : b.type} /><span>{nameOf(b)}</span>{p ? <em title={p}><Icon name="warn" />Nie mieści się</em> : <i className="chip" style={{ background: `rgb(${b.type === 'weather' ? b.measureColor : b.type === 'icon' || b.type === 'weatherIcon' ? [166, 179, 203] : b.color})` }} />}</button></li>
    })}</ul>
    {!layout.blocks.length && <p className="hint">Panel jest pusty. Zacznij od szablonu albo dodaj pierwszy blok.</p>}
    <div className={tooBig ? 'budget over' : used > 80 ? 'budget near' : 'budget'}>
      <span>Miejsce w panelu: zajęte {used}%</span><i><b style={{ width: `${Math.min(used, 100)}%` }} /></i></div>
  </>
  const props = (t?: Tab) => sel && <Props key={sel.id} b={sel} tab={t} set={put} onCopy={copy} onDelete={remove} onOrder={order} onMeasure={pickMeasure} onDraw={() => setDrawing(sel.id)} onImage={f => replaceImage(sel.id, f)} />
  const panel = <Panel blocks={layout.blocks} selected={selected} pitch={pitch} celebrate={celebrate} onSelect={select} onChange={put}
    onSlowHint={() => { try { if (!localStorage.getItem('turboindoor-slow')) { localStorage.setItem('turboindoor-slow', '1'); say({ text: 'Przesuwasz obok bloku, więc rusza się wolniej i dokładniej.' }) } } catch { /* no storage, no hint */ } }} />
  const tabs = <T extends string>(items: [T, string][], now: T, set: (t: T) => void) => <div className="tabs" role="tablist">
    {items.map(([k, t]) => <button key={k} type="button" role="tab" aria-selected={k === now} onClick={() => set(k)}>{t}</button>)}
    {sel && <Btn kind="quiet" icon="trash" label="Usuń blok" onClick={remove} />}
    {sel && <Btn kind="quiet" icon="close" label="Zamknij ustawienia bloku" onClick={() => select(null)} />}</div>

  const dockRef = useRef<HTMLDivElement>(null)
  useLayoutEffect(() => { dockRef.current?.scrollTo(0, 0) }, [selected, tab, dock])
  const canvas = layout.blocks.find((b): b is IconBlock => b.id === drawing && b.type === 'icon')
  const problem = sel ? null : layout.blocks.find(problemOf)

  // ---------- first run ----------
  if (!started && conn !== 'checking' && conn !== 'none') {
    const next = () => setStep(s => (s === 1 && city && conn !== 'demo' ? 3 : s + 1)), finish = () => { setStarted(true); setStep(0) }
    return <main key={step} className="first" style={{ height: h, top }}><div>
      {step === 0 && <><div className="hero"><Mini blocks={TEMPLATES[0].blocks} scale={4} /><i className="br a" /><i className="br b" /><i className="br c" /><i className="br d" /></div><h1>Ustawmy Twój panel</h1><p>Trzy krótkie kroki: Wi-Fi, miejsce i pierwszy układ.</p>
        <div className="row wrap"><Btn kind="primary" onClick={() => setStep(hasWifi && conn === 'ok' ? 2 : 1)}>Zaczynamy</Btn><Btn onClick={finish}>Od razu do układu</Btn></div></>}
      {step > 0 && <p className="stepno">Krok {step} z 3</p>}
      {conn === 'demo' && step > 0 && step < 3 && <p className="hint">To przykład. Nic nie trafia na panel.</p>}
      {step === 1 && <><h1>Połącz panel z domowym Wi-Fi</h1><p>Dzięki temu panel pobierze pogodę.</p>
        <Wifi api={api} status={status} onStatus={setStatus} demo={conn === 'demo'} linkFor={ip => linkWithWork(ip, work)} onDone={next} /></>}
      {step === 2 && <><h1>Gdzie wisi panel?</h1><p>Pokażemy pogodę dla tego miejsca.</p>
        <City api={api} saved={city} hasWifi={hasWifi} onSaved={n => { setCity(n); setTimeout(() => setStep(s => (s === 2 ? 3 : s)), 1200) }} /></>}
      {step === 3 && <><h1>Wybierz pierwszy układ</h1><p>Wszystko zmienisz później.</p>
        <div className="templates">{[...TEMPLATES, { name: 'Pusty panel', blocks: [] as Block[] }].map(t =>
          <button key={t.name} type="button" onClick={() => { change(l => ({ ...l, blocks: t.blocks })); finish() }}><Mini blocks={t.blocks} /><b>{t.name}</b></button>)}</div>
        {layout.blocks.length > 0 && <Btn onClick={finish}>Zostaw obecny układ</Btn>}</>}
      {step > 0 && step < 3 && <Btn kind="quiet" onClick={next}>Pomiń na razie</Btn>}
      {step === 3 && !layout.blocks.length && <Btn kind="quiet" onClick={finish}>Pomiń na razie</Btn>}
    </div></main>
  }

  return <div className={`app ${mode} ${typing ? 'typing' : ''}`} style={{ height: h, top }}>
    <header className="top">
      <h1 className="brand">TURBO<span>INDOOR</span></h1>
      <button type="button" className={`conn ${conn}`} onClick={() => setModal(conn === 'none' ? 'nopanel' : conn === 'lost' ? 'help' : 'device')} aria-label={`${connText}. Stan panelu`}><i /><span>{connText}</span></button>
      <span className="grow" />
      <Btn kind="quiet" icon="undo" label="Cofnij" disabled={!canUndo} onClick={undo} />
      <Btn kind="quiet" icon="redo" label="Ponów" disabled={!canRedo} onClick={redo} />
      <Btn kind="quiet" icon="sun" label="Jasność" onClick={() => setModal('light')} />
      <Btn kind="quiet" icon="settings" label="Ustawienia" onClick={() => setModal('settings')} />
      <Btn kind="primary" className="send" icon={sending === 'done' ? 'check' : undefined} disabled={sending === 'busy' || (!dirty && sending !== 'done')} onClick={send}>{sendText}</Btn>
    </header>
    {conn === 'lost' ? <div className="strip bad"><p><b>Brak połączenia z panelem.</b> Możesz dalej układać, zmiany są zapisane na tym urządzeniu.</p><Btn kind="quiet" onClick={() => setModal('help')}>Co zrobić?</Btn></div>
      : conn === 'demo' && mode === 'phone' && !sel && !typing ? <div className="strip"><p>Tryb próbny, bez panelu</p><Btn kind="quiet" onClick={look}>Połącz panel</Btn></div>
      : missing.length > 0 && conn === 'ok' && mode !== 'side' && !sel ? <div className="strip"><p>Do ustawienia: {missing.join(' i ')}</p><Btn kind="quiet" onClick={() => setModal(hasWifi ? 'city' : 'wifi')}>Dokończ</Btn></div> : null}

    <main className="work">
      {mode === 'wide' && <aside className="left"><h2>Warstwy</h2>{layers}<h2>Szablony</h2>{templates}</aside>}
      <section className="centre">{panel}
        {mode === 'tablet' && SAMPLE_NOTE}
        {mode === 'wide' && <p className="under">{problem ? `${nameOf(problem)}: ${problemOf(problem)}` : sel ? 'Przeciągnij blok. Obok bloku przesuwa się wolniej i dokładniej.' : dirty ? 'Zmiany nie są jeszcze na panelu.' : 'Panel pokazuje ten układ.'}<br />Pogoda w podglądzie jest przykładowa.</p>}
      </section>
      {mode === 'wide' && <aside className="right">{sel
        ? <><div className="head"><h2>{NAMES[sel.type]}</h2><span className="grow" /><Btn kind="quiet" icon="trash" label="Usuń blok" onClick={remove} /><Btn kind="quiet" icon="plus" onClick={() => select(null)}>Dodaj blok</Btn></div>{props()}</>
        : <><h2>Dodaj blok</h2>{palette}<p className="hint">Dotknij bloku na panelu, aby go zmienić.</p></>}</aside>}
      {mode === 'tablet' && <aside className="right"><h2>Dodaj blok</h2>{palette}</aside>}
      {mode === 'tablet' && <div className="below"><div>{sel ? <><div className="head"><h2>{NAMES[sel.type]}</h2><span className="grow" /><Btn kind="quiet" icon="trash" label="Usuń blok" onClick={remove} /><Btn kind="quiet" icon="close" label="Zamknij ustawienia bloku" onClick={() => select(null)} /></div>{props()}</>
        : <><h2>Szablony</h2>{templates}<p className="hint">Dotknij bloku na panelu, aby go zmienić.</p></>}</div><div><h2>Warstwy</h2>{layers}</div></div>}
      {(mode === 'phone' || mode === 'side') && <section className="dock">
        {sel ? tabs([['content', 'Treść'], ['color', 'Kolor'], ['place', 'Położenie']], tab, setTab) : tabs([['add', 'Dodaj'], ['layers', 'Warstwy'], ['templates', 'Szablony']], dock, setDock)}
        <div className="dockbody" ref={dockRef}>{sel ? props(tab) : dock === 'add' ? <>{palette}{SAMPLE_NOTE}</> : dock === 'layers' ? layers : templates}</div>
      </section>}
    </main>

    {toast && <div className="toast"><p>{toast.text}</p>{toast.action && <Btn kind="quiet" onClick={() => { toast.run?.(); setToast(null) }}>{toast.action}</Btn>}</div>}
    <input ref={pickFile} type="file" accept="image/*" hidden onChange={e => { const f = e.target.files?.[0]; e.target.value = ''; if (f) addImage(f) }} />
    <p className="sr" role="status">{announce}</p>

    {canvas && <PixelEditor block={canvas} onClose={() => setDrawing(null)} onDone={pixels => { put({ ...canvas, pixels, src: undefined }); setDrawing(null) }} />}
    {modal === 'newweather' && <MeasureWindow onPick={k => { setModal(null); add('weather', k) }} onIcon={k => { setModal(null); add('weatherIcon', k) }} onClose={() => setModal(null)} />}
    {modal === 'json' && <JsonWindow current={json} brightness={layout.brightness} onClose={() => setModal(null)}
      onLoad={l => { change(l); select(null); setModal(null); say({ text: 'Wczytano układ z JSON-a.', action: 'Cofnij', run: undo }) }} />}
    {modal === 'light' && <Dialog title="Jasność panelu" onClose={() => setModal(null)}>
      <div className="light"><Hold icon="minus" label="Ciemniej" disabled={layout.brightness <= 1} onStep={() => change(l => ({ ...l, brightness: Math.max(1, l.brightness - 1) }), 'light')} />
        <input type="range" min={1} max={100} value={layout.brightness} aria-label="Jasność" style={{ '--v': `${layout.brightness}%` } as React.CSSProperties} onChange={e => change(l => ({ ...l, brightness: +e.target.value }), 'light')} />
        <Hold icon="plus" label="Jaśniej" disabled={layout.brightness >= 100} onStep={() => change(l => ({ ...l, brightness: Math.min(100, l.brightness + 1) }), 'light')} /></div>
      <p className="big">{layout.brightness}%</p><p className="hint">Zmieni się na panelu, gdy wyślesz układ. Podgląd zostaje jasny, żeby wygodnie się układało.</p>
      <Btn kind="primary" onClick={() => setModal(null)}>Gotowe</Btn></Dialog>}
    {modal === 'full' && <Dialog title={`Za dużo o ${Math.max(1, used - 100)}%`} onClose={() => setModal(null)}>
      <p>Układ nie mieści się w pamięci panelu. {heavy ? `Najwięcej miejsca zajmuje: ${nameOf(heavy)} (${heavy.width} × ${heavy.height}).` : 'Usuń któryś blok.'}</p>
      {heavy ? <div className="row wrap"><Btn kind="primary" onClick={() => {
        const n = [48, 32, 24, 16, 12].find(s => s < Math.max(heavy.width, heavy.height)) ?? 8
        put(inside(iconOfSide(heavy, n))); setModal(null)
      }}>Zmniejsz ikonę</Btn><Btn onClick={() => { select(heavy.id); setTab('content'); setModal(null) }}>Pokaż ikonę</Btn></div> : <Btn kind="primary" onClick={() => setModal(null)}>Wróć do układu</Btn>}</Dialog>}
    {modal === 'nopanel' && <Dialog title="Nie widzę panelu" onClose={tryDemo}><p>Możesz wypróbować aplikację bez niego. Układ wyślesz później.</p>
      <div className="row wrap"><Btn kind="primary" onClick={tryDemo}>Wypróbuj bez panelu</Btn><Btn onClick={look}>Szukaj ponownie</Btn></div><details><summary>Co zrobić?</summary><Help /></details></Dialog>}
    {modal === 'needpanel' && <Dialog title="Najpierw połącz panel" onClose={() => setModal(null)}><p>Układ poczeka na tym urządzeniu.</p><Help />
      <div className="row wrap"><Btn kind="primary" onClick={look}>Szukaj panelu</Btn><Btn onClick={() => setModal(null)}>Wróć do układu</Btn></div></Dialog>}
    {modal === 'help' && <Dialog title="Brak połączenia z panelem" onClose={() => setModal(null)}><Help /><p className="hint" role="status">{note}</p>
      <div className="row wrap"><Btn kind="primary" onClick={async () => { setNote('Sprawdzam…'); if (await check()) setModal(null); else setNote('Panel nadal nie odpowiada.') }}>Sprawdź teraz</Btn><Btn onClick={() => setModal(null)}>Wróć do układu</Btn></div></Dialog>}
    {screen && <Dialog side title={{ settings: 'Ustawienia', wifi: 'Domowe Wi-Fi', city: 'Miejsce dla pogody', device: 'Stan panelu' }[modal as 'settings']} onClose={() => setModal(null)}>
      {modal !== 'settings' && <Btn kind="quiet" icon="left" onClick={() => setModal('settings')}>Wszystkie ustawienia</Btn>}
      {conn === 'demo' && <p className="hint">To przykład. Nic nie trafia na panel.</p>}
      {modal === 'settings' && <ul className="list">
        <li><button type="button" onClick={() => setModal('wifi')}><Icon name="wifi" /><span>Domowe Wi-Fi</span><small>{hasWifi ? status!.ssid || 'Połączone' : 'Niepołączone'}</small><Icon name="right" /></button></li>
        <li><button type="button" onClick={() => setModal('city')}><Icon name="pin" /><span>Miejsce dla pogody</span><small>{city ?? 'Nie ustawiono'}</small><Icon name="right" /></button></li>
        <li><button type="button" onClick={() => setModal('light')}><Icon name="sun" /><span>Jasność</span><small>{layout.brightness}%</small><Icon name="right" /></button></li>
        <li><button type="button" onClick={() => setModal('device')}><Icon name="panel" /><span>Stan panelu</span><small>{connText}</small><Icon name="right" /></button></li>
        <li><button type="button" onClick={() => setModal('json')}><Icon name="code" /><span>Własny JSON</span><Icon name="right" /></button></li></ul>}
      {modal === 'wifi' && <Wifi api={api} status={status} onStatus={setStatus} demo={conn === 'demo'} linkFor={ip => linkWithWork(ip, work)} onDone={() => setModal('settings')} />}
      {modal === 'city' && <City api={api} saved={city} hasWifi={hasWifi} onSaved={setCity} />}
      {modal === 'device' && <><dl><dt>Panel</dt><dd>{connText}</dd><dt>Domowe Wi-Fi</dt><dd>{hasWifi ? status!.ssid || 'Połączone' : 'Niepołączone'}</dd><dt>Adres panelu</dt><dd>{status?.ip ?? '—'}</dd></dl>
        <details><summary>Szczegóły techniczne</summary><dl><dt>MQTT</dt><dd>{status?.mqtt === undefined ? 'brak danych' : status.mqtt ? 'połączony' : 'niepołączony'}</dd></dl></details><p className="hint" role="status">{note}</p>
        <div className="row wrap"><Btn onClick={async () => { if (conn === 'demo') return look(); setNote('Sprawdzam…'); setNote((await check()) ? 'Odświeżono.' : 'Panel nie odpowiada.') }}>{conn === 'demo' ? 'Szukaj panelu' : 'Odśwież'}</Btn>
          <Btn kind="quiet" onClick={() => { setModal(null); change(() => ({ ...EMPTY, brightness: layout.brightness })); select(null); say({ text: 'Wyczyszczono układ.', action: 'Cofnij', run: undo }) }}>Wyczyść układ</Btn></div></>}
    </Dialog>}
  </div>
}

const SAMPLE_NOTE = <p className="hint">Pogoda w podglądzie jest przykładowa. Panel pokaże prawdziwą.</p>
const Help = () => <ol><li>Sprawdź, czy panel ma prąd.</li><li>Połącz telefon z tą samą siecią co panel.</li>
  <li>Jeśli panel nie zna Twojego Wi-Fi, odłącz go od prądu, włącz ponownie i wybierz w telefonie sieć TurboIndoor.</li></ol>
