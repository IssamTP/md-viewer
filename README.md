# MD Viewer

Lettore Markdown di sola lettura in C++23 e Qt Widgets. Apre un documento per finestra e segue il tema del sistema.

## Uso

Con **File → Apri** scegli un documento UTF-8. Puoi anche trascinarlo nella finestra o passare il percorso come primo argomento.

| Indicatore | Significato |
| --- | --- |
| Pronto | Nessun documento aperto |
| Spunta verde | Nessun problema rilevato |
| Triangolo giallo | Documento leggibile con alcune limitazioni |
| Croce rossa | Apertura impossibile |

Passa il puntatore sull’icona per leggere i dettagli o sul percorso per vederlo per intero.

Il lettore usa il dialetto GitHub di Qt senza interpretare HTML. Carica le immagini locali relative alla cartella del documento. Le immagini remote non vengono scaricate. I blocchi Mermaid, PlantUML e Graphviz restano visibili come codice. Questi casi, le immagini mancanti e i caratteri UTF-8 non validi generano un avviso. Il controllo non rileva tutte le estensioni Markdown sconosciute.

## Compilazione

Servono CMake 3.25 o successivo, un compilatore C++23 e i file di sviluppo di Qt 6.4 o successivo con Widgets.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Su Linux avvia la copia locale con `./build/md-viewer README.md`. Il file desktop per l’installazione richiede che md-viewer sia nel PATH. L’associazione predefinita ai file .md resta a scelta dell’utente.

## Licenza

MD Viewer è gratuito e distribuito con [licenza MIT](LICENSE). Copyright © 2026 IssamTP.

Qt è una dipendenza separata e mantiene le [proprie condizioni di licenza](https://www.qt.io/development/open-source-lgpl-obligations).
