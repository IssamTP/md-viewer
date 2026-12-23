# Componenti di terze parti

MD Viewer usa Qt Core, Gui e Widgets e i relativi plugin, inclusi quelli per le immagini SVG. Qt è copyright di The Qt Company Ltd e dei rispettivi autori. Il codice di MD Viewer è distribuito sotto licenza MIT. Le librerie Qt sono collegate dinamicamente e restano soggette alla GNU LGPL versione 3.

Le copie della [LGPLv3](licenses/LGPL-3) e della [GPLv3](licenses/GPL-3) sono incluse nel pacchetto. Puoi sostituire le librerie con versioni compatibili modificate e analizzare il programma per il debug di tali modifiche. Per l’AppImage puoi estrarre l’applicazione con `--appimage-extract`, sostituire le librerie in `squashfs-root/usr/lib` e avviare `squashfs-root/AppRun`. Su macOS una modifica può richiedere una nuova firma locale.

Il pacchetto DEB usa Qt fornito dal sistema. Le build portatili ufficiali di questa versione usano Qt 6.8.3. I sorgenti Qt Base e Qt SVG, inclusi i relativi avvisi di copyright e le licenze dei componenti incorporati, sono disponibili fra gli allegati della [release](https://github.com/IssamTP/md-viewer/releases/tag/v0.2.0) e nell’[archivio di Qt](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/). I componenti del sistema operativo e gli eventuali runtime del compilatore sono soggetti alle rispettive licenze.

L’AppImage utilizza anche [ICU 73.2](licenses/ICU-73.2) per il supporto Unicode.
