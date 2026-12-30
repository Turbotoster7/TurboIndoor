# TurboIndoor: aplikacja (React)

    npm install          # raz
    npm run dev          # http://localhost:5173, a z telefonu adres "Network"
    npm run build        # dist/index.html: jeden plik ze wszystkim

Bez panelu aplikacja działa w trybie próbnym. Z prawdziwą płytką (PowerShell):

    $env:BOARD='http://ADRES_PLYTKI'; npm run dev

## Czego aplikacja oczekuje od płytki

| Metoda i adres | Wysyła | Dostaje |
|---|---|---|
| GET /api/wifi/status | | `{"connected":true,"ssid":"Dom","ip":"192.168.1.42","mqtt":true}`, po nieudanym łączeniu dodatkowo `"error":"password"` lub `"error":"other"` |
| GET /api/wifi/scan | | `[{"ssid":"Dom","rssi":-48,"secure":true}]` |
| POST /api/wifi | `{"ssid":"Dom","password":"..."}` | 200 od razu, łączenie potem (aplikacja sama pyta o status) |
| GET /api/layout | | zapisany layout albo 404 |
| POST /api/layout | cały layout, do 16384 B (`maxLayout` w `memory.hpp`) | 200, a gdy zły: 400 |
| POST /api/location | `{"lat":52.23,"lon":21.01}` | 200 |

Jasność jest w layoucie (`system.Brightnes`), nie ma osobnego adresu.
Po zmianie fontów w `main/display/bitmaps`: `npm run fonts`.
