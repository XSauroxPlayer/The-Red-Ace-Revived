# The Red Ace Revived

*[Read in English](README.md)*

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/xsauroxplayer)

![La missione 1 in 21:9 a 3440x1440](docs/screenshot.png)

**Master of the Skies: The Red Ace** (Small Rockets, 2002) su Windows 10 e 11. Il gioco era fatto per DirectDraw e
Direct3D 6 su Windows 98/XP. Questo progetto gli dà un nuovo `ddraw.dll`: DirectDraw e Direct3D, scritti da zero, che
disegnano il 3D del gioco con Direct3D 11 alla risoluzione del monitor, anche in widescreen.

Il gioco resta identico su disco. La correzione è una DLL accanto a `RedAce.exe` e un file di impostazioni; Windows
carica la DLL insieme al gioco, quindi si avvia il gioco come sempre.

## Giocare

1. Scarica `TheRedAce-Revived.zip` dalla pagina [Releases](../../releases) ed estrailo.
2. Avvia `The Red Ace\RedAce.exe`.

Non serve installare nulla. Il gioco va in una finestra senza bordi a schermo intero, scalata al monitor, senza cambiare
la risoluzione dello schermo.

**Widescreen:** nel gioco vai in Options > Video Options e scegli una delle modalità con la forma del tuo monitor (su
un 3440x1440: 1146x480, 1432x600, 1834x768). Quella a 480 righe tiene gli strumenti e la mappa grandi come nel 2002; il
3D viene comunque disegnato alla risoluzione del monitor. La visuale si allarga, i menu riempiono lo schermo. 640x480
dà l'immagine 4:3 originale.

Comandi: il mouse pilota l'aereo (sinistra / destra rollio, avanti / indietro beccheggio, tasto sinistro mitragliatrici,
tasto destro bombe), A / Z regolano il motore, le frecce muovono la telecamera. Per pilotare con la tastiera scegli
Options > Controls > *Set to default for: Keyboard* (frecce per volare, `.` / `,` motore, Shift destro mitragliatrici,
Ctrl destro bombe, W A S D telecamera); lì si può cambiare ogni azione.

## Cosa sistema

- **Grafica.** Il nuovo `ddraw.dll` implementa quello che il gioco usa di DirectDraw 4 e Direct3D 6 (e delle interfacce
  più vecchie). Il 3D è disegnato dalla scheda video alla grandezza che ha sullo schermo (1920x1440 per 640x480 su un
  monitor 1440p); un renderer software resta come riserva. Con il DirectDraw di Windows la prima missione non superava
  la schermata di caricamento nelle nostre prove.
- **Schermo intero.** Con il DirectDraw di Windows il gioco porta il monitor a 640x480 e mostra una barra del titolo
  spuria in alto a sinistra. Ora riempie il monitor come finestra senza bordi e resta in primo piano.
- **Widescreen.** Il 3D del gioco allarga già la visuale con lo schermo; la pagina Video Options offriva solo quattro
  modalità 4:3. Il nostro DirectDraw offre modalità con la forma del monitor, e si possono scegliere tutte.
- **Il mouse.** Il gioco prendeva il mouse in modo esclusivo, che su Windows 11 blocca il cursore.
- **Fotogrammi.** Al massimo 60 al secondo: il gioco trasforma il movimento del mouse di ogni fotogramma in movimento
  della cloche, e più in alto l'aereo non segue bene il mouse.

## Impostazioni

`RedAceRevived.ini`, accanto al gioco:

| Sezione | Chiave | Valori (predefinito per primo) | Effetto |
| --- | --- | --- | --- |
| `[display]` | `mode` | `fullscreen`, `window` | fullscreen è una finestra senza bordi scalata al monitor |
| `[display]` | `topmost` | `1`, `0` | tiene la finestra del gioco sopra le altre |
| `[display]` | `filter` | `sharp`, `smooth` | scalatura dell'immagine 2D (menu, strumenti) |
| `[display]` | `integer_scale` | `0`, `1` | 1 = scala l'immagine solo per numeri interi |
| `[display]` | `render_scale` | `0`, `1`..`8` | risoluzione 3D: 0 = la più alta che lo schermo permette, 1 = la modalità del gioco, n = n volte |
| `[display]` | `renderer` | `gpu`, `cpu` | Direct3D 11, o il renderer software se la scheda video dà problemi |
| `[display]` | `fill_cracks` | `1`, `0` | chiude le sottili fessure tra i poligoni che si vedono ad alta risoluzione |
| `[display]` | `max_fps` | `60`, *n*, `0` | fotogrammi al secondo massimi; 0 = la frequenza del monitor (i comandi del mouse in volo ne soffrono) |
| `[mouse]` | `capture` | `auto`, `on`, `off` | tiene il cursore nel gioco (auto = solo a schermo intero) |
| `[debug]` | `log` | `1`, `0`, `2` | `ddraw_log.txt`: 0 niente, 1 problemi, 2 tutto |
| `[keys]` | *TastoGioco* | *TuoTasto*`, `*TuoTasto*... | rimappa i tasti, es. `Space = LCtrl, Enter`; nomi come in `wrapper\src\input.c` |

Le impostazioni del gioco (modalità video, distanza visiva, audio, comandi) sono in `redace.ini`, e si cambiano dal suo
menu Options.

Se la finestra del gioco perde il fuoco (Alt+Tab), il gioco si riduce a icona, come ha sempre fatto; cliccalo nella
barra delle applicazioni.

## Compilare

Servono Python 3 (con `capstone` solo per `tools\disasm.py`), 7-Zip e Visual Studio 2022 con C++. Il gioco non è in
questo repository: metti la cartella del gioco installato, `Master of the Skies - The Red Ace 1.03` (versione RealArcade
1.03, `RedAce.exe` MD5 `8ddc77b548cd88a76182e95e8fb58019`), nella cartella del repository, o passane il percorso.

```
powershell -ExecutionPolicy Bypass -File tools/make_dist.ps1 [-Src "percorso\Master of the Skies - The Red Ace 1.03"]
```

Esegue `build.bat` (la DLL), `tools\build.py` (la cartella del gioco, senza i file del launcher RealArcade), poi scrive
`dist\The Red Ace\` e `dist\TheRedAce-Revived.zip`. Per lo sviluppo, `python tools\build.py` crea `game\` e `build.bat`
ci mette la DLL.

I sorgenti sono in `wrapper\src\` (`game.c` contiene gli agganci e le patch del gioco), gli strumenti in `tools\`, il
funzionamento del gioco e del port in `NOTES.md` (in inglese).

## Test

`tools\run_test.ps1` avvia il gioco, esegue tasti e movimenti del mouse programmati, lo chiude e riassume cosa è
successo; le variabili d'ambiente `RAW_*` sono descritte nel [README inglese](README.md#testing).

## Licenza

Il codice di questo repository è sotto [licenza MIT](LICENSE). Master of the Skies: The Red Ace e i suoi dati
appartengono ai rispettivi titolari dei diritti.

## Supporto

Questo progetto è gratuito. Se ti è utile, puoi [offrirmi un caffè su Ko-fi](https://ko-fi.com/xsauroxplayer).
