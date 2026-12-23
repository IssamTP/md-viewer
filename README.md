# MD Viewer

![Icona di MD Viewer](packaging/md-viewer.png)

Lettore Markdown di sola lettura in C++23 e Qt Widgets. Apre più documenti in schede e segue il tema del sistema.

[Scarica MD Viewer 0.2.0](https://github.com/IssamTP/md-viewer/releases/tag/v0.2.0) · [Novità e limiti noti](CHANGELOG.md)

![Anteprima di MD Viewer su Linux](docs/anteprima.png)

## Versione web

[Apri MD Viewer nel browser](https://issamtp.github.io/md-viewer/). La stessa interfaccia Qt Widgets e lo stesso codice C++ sono compilati in WebAssembly. JavaScript serve al caricamento e all’integrazione con il browser tramite Qt ed Emscripten.

Usa **File → Apri** oppure trascina uno o più documenti nella finestra. La lettura avviene sul dispositivo. Il browser fornisce il nome del file e non concede accesso automatico alle immagini o ai documenti vicini. Due file con lo stesso nome possono quindi occupare schede diverse. Per chiudere una scheda usa la sua × o **File → Chiudi documento**. Ctrl+W è riservato al browser.

La selezione multipla usa un’API interna di Qt WebAssembly 6.8.3, da ricontrollare quando si aggiorna Qt. Le istruzioni riproducibili per Linux sono in [pages.yml](.github/workflows/pages.yml). Esegui i comandi dei passi di installazione e compilazione dalla radice del progetto, ciascun passo in una nuova shell Bash con CMake, Ninja, Git, curl e Python 3.12 disponibili. Per la prova locale esegui `python3 -m http.server 8000 --bind 127.0.0.1 --directory build-web/site` e apri `http://127.0.0.1:8000/`.

Il codice originale rimane MIT. La [distribuzione web con Qt statico e launcher Qt](packaging/licenze.html) include la GPLv3 e i sorgenti corrispondenti.

## Installazione

Scegli il pacchetto della tua piattaforma dalla pagina della versione di prova.

| Sistema | Pacchetto | Avvio |
| --- | --- | --- |
| Debian 13, Ubuntu 24.04 e derivate compatibili, amd64 | DEB | Apri il file con il gestore dei pacchetti |
| Linux x86-64, con X11 o XWayland | AppImage | Rendi il file eseguibile dalle proprietà e aprilo |
| Windows x64 | EXE oppure ZIP | Avvia il programma di installazione oppure estrai lo ZIP e apri `bin/md-viewer.exe` |

L’AppImage è compilata su Ubuntu 24.04 e richiede librerie di sistema compatibili. Se FUSE non è disponibile puoi avviarla con `--appimage-extract-and-run`. Windows può segnalare l’assenza di una firma certificata.

La build sperimentale per macOS è disponibile tramite esecuzione manuale di GitHub Actions. Il DMG non fa parte della pre-release.

Per controllare un download su Linux, salva anche `SHA256SUMS` nella stessa directory ed esegui `sha256sum --ignore-missing -c SHA256SUMS`.

## Uso

L’interfaccia segue la lingua del sistema o del browser. Usa l’italiano se è la lingua principale, altrimenti l’inglese.

I titoli del documento formano un **indice navigabile** a sinistra. Fai clic su una voce o selezionala con le frecce e premi Invio. Trascina il divisore per regolare la larghezza. Per mostrare o nascondere il pannello usa **Visualizzazione → Indice**, la relativa icona nella barra degli strumenti o **F9**. Se il documento non contiene titoli, lo spazio resta interamente dedicato alla lettura.

In **Visualizzazione → Carattere** oppure con l’icona **Aa** scegli famiglia, dimensione di base e colore. L’anteprima si aggiorna durante la scelta. Conferma con **OK** per applicare le impostazioni fino alla chiusura dell’applicazione o al ricaricamento della pagina. Un titolo di primo livello è grande una volta e mezza il testo di base.

Con **File → Apri** scegli uno o più documenti UTF-8. Puoi anche trascinarli nella finestra. Su desktop puoi passare più percorsi da riga di comando, ad esempio `md-viewer README.md CHANGELOG.md`. Riaprire lo stesso percorso attiva la scheda esistente. Per rileggere il file dal disco, chiudilo e riaprilo.

La barra delle schede compare dal secondo documento. Trascina le schede per riordinarle. Ogni scheda conserva la posizione di lettura e la visibilità dell’indice. Il carattere scelto vale per tutte le schede della finestra. La barra di stato segue il documento attivo.

**File → Chiudi documento** chiude la scheda attiva e dopo l’ultima riporta la finestra allo stato **Pronto**. Su desktop puoi anche usare **Ctrl+W**.

| Indicatore | Significato |
| --- | --- |
| Pronto | Nessun documento aperto |
| Spunta verde | Nessun problema rilevato |
| Triangolo giallo | Documento leggibile con alcune limitazioni |
| Croce rossa | Apertura impossibile |

Passa il puntatore sull’icona per leggere i dettagli o sul percorso per vederlo per intero.

Il lettore usa il dialetto GitHub di Qt e riconosce le coppie semplici `<sup>…</sup>` e `<sub>…</sub>` per apici e pedici al di fuori del codice. Il resto dell’HTML non viene interpretato. Carica le immagini locali relative alla cartella del documento. Le immagini remote non vengono scaricate. I blocchi Mermaid, PlantUML e Graphviz restano visibili come codice. Questi casi, le immagini mancanti e i caratteri UTF-8 non validi generano un avviso. Il controllo non rileva tutte le estensioni Markdown sconosciute.

### Aggiornamenti

**? → Verifica presenza aggiornamenti** confronta la versione in uso con le ultime 100 release pubbliche di GitHub che usano il formato `vX.Y.Z`, incluse le pre-release. La richiesta parte solo quando scegli la voce di menu. Non contiene il nome né il contenuto del documento. Il pulsante **Apri su GitHub** consente di consultare il rilascio. Il programma non scarica o installa aggiornamenti automaticamente.

## Compilazione

Servono CMake 3.25 o successivo, un compilatore C++23 e i file di sviluppo di Qt 6.4 o successivo con Widgets e Network.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Su Linux avvia la copia locale con `./build/md-viewer README.md`. Il file desktop per l’installazione richiede che md-viewer sia nel PATH. L’associazione predefinita ai file .md resta a scelta dell’utente.

## Creare un rilascio

Aggiorna la versione in CMake e la cronologia delle modifiche. Verifica le build su `main` prima di inviare un tag annotato `vX.Y.Z` corrispondente alla versione. GitHub Actions ricompila, esegue CTest e pubblica gli allegati solo se Linux e Windows superano i controlli. I tag `v0.*` e quelli con un suffisso preceduto da un trattino generano una pre-release.

## Licenza

MD Viewer è gratuito e distribuito con [licenza MIT](LICENSE). Copyright © 2026 IssamTP.

Vedi gli [avvisi di terze parti](THIRD_PARTY.md). Qt è una dipendenza separata e mantiene le [proprie condizioni di licenza](https://www.qt.io/development/open-source-lgpl-obligations).
