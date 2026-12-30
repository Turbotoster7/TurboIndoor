import { useState } from 'react'
import { MEASURE_NAMES } from './data'
import { formatValue, MEASURES, readPasted, SAMPLE, type Layout } from './engine'
import { Btn, Dialog, Icon, WeatherPicture } from './ui'

/** The "Pogoda" window: an icon that follows the weather, or one measurement. */
export function MeasureWindow({ onPick, onIcon, onClose }: { onPick: (key: number) => void; onIcon: (key: number) => void; onClose: () => void }) {
  const group = (title: string, day: boolean) => <section><h3>{title}</h3><ul className="list">{MEASURE_NAMES.filter(m => !!m.day === day).map(m => {
    const q = MEASURES.find(x => x.key === m.key)!
    return <li key={m.key}><button type="button" onClick={() => onPick(m.key)}>
      <Icon name={m.icon} /><span>{m.label}</span><small>np. {formatValue(SAMPLE[m.key]!, q.decimals).replace('.', ',')}{q.unit && ' ' + q.unit}</small></button></li>
  })}</ul></section>
  return <Dialog title="Pogoda" onClose={onClose}><p>Co ma pokazywać ten blok?</p>
    <section><h3>Ikona pogody</h3><div className="wicons">{([[2, 'Ikona teraz'], [4, 'Ikona na dziś']] as const).map(([key, t]) =>
      <button key={key} type="button" onClick={() => onIcon(key)}><WeatherPicture id={key} /><b>{t}</b></button>)}</div>
      <p className="hint">Zmienia się sama razem z pogodą. Tu widać przykład.</p></section>
    {group('Pomiar teraz', false)}{group('Pomiar na cały dzień', true)}</Dialog>
}

export function JsonWindow({ current, brightness, onLoad, onClose }: { current: string; brightness: number; onLoad: (l: Layout) => void; onClose: () => void }) {
  const [text, setText] = useState(''), [problems, setProblems] = useState<string[]>([]), [partial, setPartial] = useState<Layout | null>(null), [note, setNote] = useState('')
  const load = () => {
    const r = readPasted(text, brightness)
    if (r.layout && !r.problems.length) return onLoad(r.layout)
    setProblems(r.problems); setPartial(r.layout?.blocks.length ? r.layout : null)
  }
  return <Dialog title="Własny JSON" keep onClose={onClose}>
    <p>Wklej cały układ, samą listę bloków albo jeden blok. Zastąpi obecny układ, ale możesz to cofnąć.</p>
    <label className="field"><span className="lab">JSON</span>
      <textarea className="code" value={text} rows={10} spellCheck={false} autoCapitalize="none" autoCorrect="off" placeholder={'{ "blocks": [ … ] }'}
        onChange={e => { setText(e.target.value); setProblems([]); setPartial(null) }} /></label>
    {problems.length > 0 && <ul className="warnline" role="alert">{problems.slice(0, 6).map(p => <li key={p}>{p}</li>)}{problems.length > 6 && <li>I jeszcze {problems.length - 6}.</li>}</ul>}
    <div className="row wrap"><Btn kind="primary" disabled={!text.trim()} onClick={load}>Wczytaj</Btn>
      {partial && <Btn onClick={() => onLoad(partial)}>Wczytaj bez błędnych</Btn>}
      <Btn onClick={() => { setText(JSON.stringify(JSON.parse(current), null, 2)); setProblems([]); setPartial(null) }}>Wstaw obecny układ</Btn>
      <Btn kind="quiet" icon="copy" disabled={!text} onClick={async () => { try { await navigator.clipboard.writeText(text); setNote('Skopiowano.') } catch { setNote('Przeglądarka nie pozwala kopiować. Zaznacz tekst i skopiuj go ręcznie.') } }}>Kopiuj</Btn></div>
    <p className="hint" role="status">{note}</p>
  </Dialog>
}
