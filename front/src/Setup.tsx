import { useEffect, useMemo, useRef, useState } from 'react'
import { Rejected, type Api, type Network, type Status } from './api'
import { CITIES, plain } from './data'
import { Btn, Icon } from './ui'

const H = ({ children }: { children: string }) => <h3 tabIndex={-1}>{children}</h3>
type WifiStep = 'scan' | 'list' | 'failed' | 'form' | 'wait' | 'lost' | 'silent' | 'done'

export function Wifi({ api, status, onStatus, demo, linkFor, onDone }:
  { api: Api; demo: boolean; status: Status | null; onStatus: (s: Status) => void; linkFor: (ip: string) => string; onDone: () => void }) {
  const [step, setStep] = useState<WifiStep>('scan'), [nets, setNets] = useState<Network[]>([])
  const [ssid, setSsid] = useState(''), [password, setPassword] = useState(''), [byHand, setByHand] = useState(false), [open, setOpen] = useState(false)
  const [show, setShow] = useState(false), [error, setError] = useState(''), [copied, setCopied] = useState(''), [got, setGot] = useState<Status | null>(null)
  const run = useRef(0)
  const box = useRef<HTMLDivElement>(null)
  useEffect(() => () => { run.current++ }, [])
  useEffect(() => { if (step !== 'scan') box.current?.querySelector<HTMLElement>('h3')?.focus() }, [step])

  const scan = async () => {
    const me = ++run.current
    setStep('scan')
    try { const n = await api.scan(); if (me === run.current) { setNets(n); setStep('list') } } catch { if (me === run.current) setStep('failed') }
  }
  useEffect(() => { scan() }, [])
  const choose = (n: Network | null) => {
    run.current++
    setSsid(n?.ssid ?? ''); setByHand(!n); setOpen(n ? !n.secure : false); setPassword(''); setError(''); setStep('form')
  }

  const watch = async (me: number) => {
    const t0 = Date.now()
    while (me === run.current && Date.now() - t0 < 45000) {
      try {
        const s = await api.status()
        if (me !== run.current) return
        onStatus(s)
        if (s.connected && s.ssid === ssid) { setGot(s); setPassword(''); setStep('done'); return }
        if (s.error && Date.now() - t0 > 1000) {
          setError(s.error === 'password' ? 'Hasło się nie zgadza. Sprawdź wielkie i małe litery.' : `Nie udało się połączyć z ${ssid}. Sprawdź hasło i odległość od routera.`)
          setStep('form')
          return
        }
        if (Date.now() - t0 > 20000) { setError(`Nie udało się połączyć z ${ssid}. Sprawdź hasło i odległość od routera.`); setStep('form'); return }
      } catch { if (me === run.current && Date.now() - t0 > 12000) setStep('lost') } // expected: the board changes networks
      await new Promise(r => setTimeout(r, 2000))
    }
    if (me === run.current) setStep('silent')
  }
  const connect = async () => {
    if (!ssid.trim()) return setError('Wpisz nazwę sieci.')
    if (!open && !byHand && !password) return setError('Wpisz hasło.')
    const me = ++run.current
    setError(''); setStep('wait')
    try { await api.connect(ssid, password) } catch (e) {
      if (me === run.current && e instanceof Rejected) { setError(`Nie udało się połączyć z ${ssid}. Sprawdź hasło i odległość od routera.`); setStep('form'); return }
    }
    watch(me)
  }
  const again = () => { const me = ++run.current; setStep('wait'); watch(me) }

  return <div ref={box} className="flow">
    {status?.connected && step !== 'done' && <p className="hint">Panel jest teraz w sieci {status.ssid || 'domowej'}.</p>}
    {step === 'scan' && <><H>Szukam sieci…</H><p>To potrwa kilka sekund.</p><div className="busy" /><Btn onClick={() => choose(null)}>Wpisz nazwę ręcznie</Btn></>}
    {step === 'list' && <>{nets.length ? <><H>Wybierz domową sieć</H><ul className="list">{nets.map(n =>
      <li key={n.ssid}><button type="button" onClick={() => choose(n)}><Icon name="wifi" /><span>{n.ssid}</span>
        <small>{n.rssi > -60 ? 'mocny sygnał' : n.rssi > -75 ? 'dobry sygnał' : 'słaby sygnał'}</small>{n.secure ? <Icon name="lock" /> : <small>bez hasła</small>}</button></li>)}</ul></>
      : <><H>Nie widać żadnej sieci</H><p>Przenieś panel bliżej routera i spróbuj ponownie.</p></>}
      <div className="row wrap"><Btn onClick={scan}>Szukaj ponownie</Btn><Btn onClick={() => choose(null)}>Nie widzę swojej sieci</Btn></div></>}
    {step === 'failed' && <><H>Nie udało się wyszukać sieci</H><p>Spróbuj jeszcze raz albo wpisz nazwę.</p>
      <div className="row wrap"><Btn onClick={scan}>Szukaj ponownie</Btn><Btn onClick={() => choose(null)}>Wpisz nazwę ręcznie</Btn></div></>}
    {step === 'form' && <form onSubmit={e => { e.preventDefault(); connect() }}>
      <H>{byHand ? 'Wpisz nazwę sieci' : open ? 'Ta sieć nie ma hasła' : `Hasło do sieci ${ssid}`}</H>
      {byHand && <label className="field"><span className="lab">Nazwa sieci</span>
        <input value={ssid} maxLength={32} autoCapitalize="none" autoCorrect="off" spellCheck={false} onChange={e => setSsid(e.target.value)} /></label>}
      {!open && <label className="field"><span className="lab">Hasło</span>
        <input value={password} type={show ? 'text' : 'password'} maxLength={63} autoComplete="off" autoCapitalize="none" autoCorrect="off" spellCheck={false} aria-invalid={!!error} onChange={e => setPassword(e.target.value)} /></label>}
      {!open && <label className="check"><input type="checkbox" checked={show} onChange={e => setShow(e.target.checked)} />Pokaż hasło</label>}
      {error ? <p className="warnline" role="alert">{error}</p> : <p className="hint">Wielkość liter ma znaczenie.</p>}
      <div className="row wrap"><button className="btn primary" type="submit"><span>Połącz</span></button><Btn onClick={scan}>Wybierz inną sieć</Btn></div>
    </form>}
    {step === 'wait' && <><H>{`Łączę panel z siecią ${ssid}…`}</H><p>To potrwa do 10 sekund. Telefon może na chwilę stracić połączenie z panelem.</p><div className="busy" /></>}
    {step === 'lost' && <><H>Czekam na panel…</H><p>Sprawdź, czy telefon jest w sieci TurboIndoor. Resztę zrobimy sami.</p><div className="busy" /></>}
    {step === 'silent' && <><H>Panel się nie odzywa</H><p>Możliwe, że już działa w domowej sieci. Jeśli panel pokazuje pogodę, połącz telefon z siecią {ssid}. Jeśli nie, wróć do sieci TurboIndoor.</p>
      <div className="row wrap"><Btn kind="primary" onClick={again}>Sprawdź teraz</Btn><Btn onClick={scan}>Zacznij od nowa</Btn></div></>}
    {step === 'done' && got && <><H>Panel jest w Twojej sieci</H>
      {demo ? <><p>W prawdziwym panelu pojawi się tu jego nowy adres.</p><Btn kind="primary" onClick={onDone}>Dalej</Btn></> : got.ip && got.ip !== location.hostname ? <><ol><li>Połącz telefon z siecią {ssid}.</li><li>Otwórz nowy adres panelu:</li></ol><p className="address">http://{got.ip}</p>
        <div className="row wrap"><a className="btn primary" href={linkFor(got.ip)}><span>Otwórz nowy adres</span></a>
          <Btn onClick={async () => { try { await navigator.clipboard.writeText(linkFor(got.ip!)); setCopied('Skopiowano') } catch { setCopied('Przepisz adres widoczny wyżej') } }}>{copied || 'Skopiuj adres'}</Btn>
          <Btn kind="quiet" onClick={onDone}>Zostań tutaj</Btn></div>
        <p className="hint">Sieć TurboIndoor wyłączy się po kilku minutach. Zapisz nowy adres.</p></> : <Btn kind="primary" onClick={onDone}>Dalej</Btn>}</>}
  </div>
}

export function City({ api, saved, hasWifi, onSaved }: { api: Api; saved: string | null; hasWifi: boolean; onSaved: (name: string) => void }) {
  const [q, setQ] = useState(''), [pick, setPick] = useState<{ name: string; lat: number; lon: number } | null>(null)
  const [lat, setLat] = useState(''), [lon, setLon] = useState(''), [msg, setMsg] = useState<{ ok: boolean; text: string } | null>(null), [busy, setBusy] = useState(false)
  const found = useMemo(() => CITIES.filter(c => plain(c[0]).includes(plain(q.trim()))).slice(0, q ? 8 : 6), [q])
  const save = async (p: { name: string; lat: number; lon: number }) => {
    setBusy(true); setMsg(null)
    try {
      await api.sendPlace({ lat: p.lat, lon: p.lon })
      setMsg({ ok: true, text: hasWifi ? `Zapisano. Pogoda będzie dla: ${p.name}.` : 'Miejsce zapisane. Pogoda pojawi się po połączeniu z Wi-Fi.' })
      onSaved(p.name)
    } catch { setMsg({ ok: false, text: 'Nie udało się zapisać. Sprawdź połączenie z panelem i spróbuj ponownie.' }) }
    setBusy(false)
  }
  const manual = () => {
    const a = parseFloat(lat.replace(',', '.').replace('−', '-')), o = parseFloat(lon.replace(',', '.').replace('−', '-'))
    if (!(a >= -90 && a <= 90)) return setMsg({ ok: false, text: 'Szerokość musi być od −90 do 90.' })
    if (!(o >= -180 && o <= 180)) return setMsg({ ok: false, text: 'Długość musi być od −180 do 180.' })
    save({ name: `${a}, ${o}`.replace(/\./g, ','), lat: a, lon: o })
  }
  const gps = () => {
    setMsg({ ok: true, text: 'Sprawdzam położenie…' })
    navigator.geolocation.getCurrentPosition(
      p => save({ name: 'położenie telefonu', lat: +p.coords.latitude.toFixed(2), lon: +p.coords.longitude.toFixed(2) }),
      () => setMsg({ ok: false, text: 'Telefon nie podał położenia. Wybierz miasto z listy.' }), { timeout: 10000 })
  }
  return <div className="flow">
    {saved && <p className="hint">Teraz: {saved}</p>}
    <label className="field"><span className="lab">Wpisz miasto</span><input value={q} autoComplete="off" onChange={e => { setQ(e.target.value); setPick(null) }} /></label>
    {found.length ? <ul className="list">{found.map(([name, a, o]) => <li key={name}><button type="button" aria-pressed={pick?.name === name} onClick={() => { setPick({ name, lat: a, lon: o }); setMsg(null) }}>
      <Icon name="pin" /><span>{name}</span>{pick?.name === name && <Icon name="check" />}</button></li>)}</ul>
      : <div><h3>Nie ma tego miasta na liście</h3><p>Wybierz większe miasto w pobliżu albo podaj współrzędne.</p></div>}
    <Btn kind="primary" disabled={!pick || busy} onClick={() => pick && save(pick)}>{busy ? 'Zapisuję…' : pick ? `Zapisz: ${pick.name}` : 'Wybierz miasto z listy'}</Btn>
    {msg && <p className={msg.ok ? 'okline' : 'warnline'} role="status">{msg.text}</p>}
    {window.isSecureContext && 'geolocation' in navigator && <Btn icon="pin" onClick={gps}>Użyj położenia telefonu</Btn>}
    <details><summary>Podaj współrzędne</summary>
      <label className="field"><span className="lab">Szerokość, np. 52,23</span><input value={lat} inputMode="text" onChange={e => setLat(e.target.value)} /></label>
      <label className="field"><span className="lab">Długość, np. 21,01</span><input value={lon} inputMode="text" onChange={e => setLon(e.target.value)} /></label>
      <Btn disabled={busy} onClick={manual}>Zapisz współrzędne</Btn></details>
  </div>
}
