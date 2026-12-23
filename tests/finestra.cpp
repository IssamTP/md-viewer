#include "finestra.hpp"
#include "aggiornamenti.hpp"
#include <QApplication>
#include <QFile>
#include <QLabel>
#include <QLocale>
#include <QMenuBar>
#include <QPointer>
#include <QScrollBar>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextBrowser>
#include <QToolButton>
#include <QTreeWidget>

namespace {
void verifica(bool condizione, const char *messaggio) {
    if (!condizione) {
        qFatal("%s", messaggio);
    }
}
} // namespace
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    verifica(ultimaVersione(R"([{"tag_name":"v0.9.9"},{"tag_name":"v0.10.0","prerelease":true},
                                 {"tag_name":"v1.0.0","draft":true},{"tag_name":"v0.8.0"},
                                 {"tag_name":"v2.0.0-test"}])") == QVersionNumber(0, 10, 0),
             "Confronto numerico di rilasci e anteprime");
    verifica(ultimaVersione("{}").isNull() && ultimaVersione("[]").isNull() &&
                 ultimaVersione("errore").isNull(),
             "Risposta GitHub non valida");
    for (const auto lingua : {"it_IT", "en_US", "fr_FR"}) {
        QLocale::setDefault(QLocale(lingua));
        const bool italiano = QLocale().language() == QLocale::Italian;
        Finestra provaLingua;
        const auto menu = provaLingua.menuBar()->actions();
        verifica(menu.first()->menu()->actions().first()->text() == (italiano ? "&Apri" : "&Open"),
                 "Apertura localizzata");
        verifica(menu.last()->menu()->actions().first()->text() ==
                     (italiano ? "Informazioni su..." : "About..."),
                 "Informazioni localizzate");
        verifica(menu.last()->menu()->actions().last()->text() ==
                     (italiano ? "Verifica presenza aggiornamenti" : "Check for updates"),
                 "Controllo aggiornamenti localizzato");
        const auto etichette = provaLingua.statusBar()->findChildren<QLabel *>();
        verifica(etichette.first()->text() == (italiano ? "Pronto" : "Ready"), "Stato localizzato");
        provaLingua.apriDati("file.md", "![foto](assente.png)");
        verifica(etichette.last()->accessibleName().contains(italiano ? "Immagine" : "Image"),
                 "Avviso localizzato");
    }
    QLocale::setDefault(QLocale::system());
    QTemporaryDir dir;
    verifica(dir.isValid(), "Directory temporanea");
    Finestra finestra;
    finestra.show();
    auto vista = finestra.findChild<QTextBrowser *>();
    verifica(vista && vista->isReadOnly() && finestra.stato() == Stato::Pronto, "Avvio");
    verifica(finestra.menuBar()->actions().size() == 2, "Menu");
    finestra.apriDati("Prova.md", "# Titolo\n\nTesto locale");
    verifica(finestra.stato() == Stato::Successo && vista->toPlainText().contains("Testo locale"),
             "Apertura da memoria");
    finestra.chiudiDocumento();
    verifica(finestra.stato() == Stato::Pronto && vista->toPlainText().isEmpty(),
             "Chiusura documento");
    const auto indice = finestra.findChild<QTreeWidget *>();
    auto pulsante = qobject_cast<QToolButton *>(finestra.menuBar()->cornerWidget());
    verifica(indice && pulsante && indice->isHidden(), "Indice assente dopo la chiusura");
    const QByteArray lungo = QByteArray("Riga di prova.\n\n").repeated(40);
    finestra.apriDati("Indice.md", "# Titolo\n\n### **Esempio**\n\n```\n# Ignorato\n```\n\n" +
                                       lungo + "## Esempio\n\n###### Dettaglio\n\n" + lungo +
                                       "# Fine");
    app.processEvents();
    verifica(indice->isVisible() && indice->topLevelItemCount() == 2, "Titoli principali");
    auto primo = indice->topLevelItem(0);
    verifica(primo->childCount() == 2 && primo->child(0)->text(0) == "Esempio" &&
                 primo->child(1)->childCount() == 1,
             "Gerarchia con livelli saltati");
    indice->itemClicked(primo->child(1), 0);
    verifica(vista->textCursor().position() == vista->toPlainText().lastIndexOf("Esempio") &&
                 vista->verticalScrollBar()->value() > 0,
             "Vai al secondo titolo omonimo");
    indice->itemActivated(primo, 0);
    verifica(vista->textCursor().position() == 0, "Navigazione da tastiera");
    pulsante->click();
    verifica(indice->isHidden(), "Nascondi indice");
    pulsante->click();
    verifica(indice->isVisible(), "Mostra indice");
    finestra.apriDati("Prova.md", "Senza titoli");
    verifica(indice->isHidden() && indice->topLevelItemCount() == 0, "Sostituzione documento");
    const auto percorso = dir.filePath("Caffè e tè.md");
    auto prova = [&](const QByteArray &testo, Stato atteso, const char *nome) {
        QFile file(percorso);
        verifica(file.open(QIODevice::WriteOnly) && file.write(testo) == testo.size(), "Scrittura");
        file.close();
        finestra.apri(percorso);
        app.processEvents();
        verifica(finestra.stato() == atteso, nome);
    };
    prova(
        "# MD Viewer\n\nLettore **Markdown** per appunti e documenti.\n\n## Scorciatoie\n\n- Apri "
        "con `Ctrl+O`\n- Trascina un file nella finestra\n\n> Il documento è in sola lettura.\n\n| "
        "Menu | Azione |\n| --- | --- |\n| File | Apri |\n| ? | Informazioni su... |",
        Stato::Successo, "Markdown");
    verifica(vista->document()->begin().blockFormat().headingLevel() == 1, "Titolo");
    if (argc > 1) {
        finestra.grab().save(argv[1]);
    }
    QPointer<QTextDocument> precedente = vista->document();
    prova("![foto](assente.png)", Stato::Avviso, "Immagine mancante");
    verifica(precedente.isNull(), "Rilascio del documento precedente");
    QImage immagine(8, 8, QImage::Format_RGB32);
    immagine.fill(Qt::green);
    verifica(immagine.save(dir.filePath("foto.png")), "Creazione immagine");
    prova("![foto](foto.png)", Stato::Successo, "Immagine relativa");
    prova("![foto](https://example.org/foto.png)", Stato::Avviso, "Immagine remota");
    prova("```mermaid\ngraph TD\nA-->B\n```", Stato::Avviso, "Mermaid");
    prova("```cpp\nint main() {}\n```", Stato::Successo, "Codice");
    prova("test\xff", Stato::Avviso, "UTF-8");
    prova(QByteArray("a\0b", 3), Stato::Errore, "Binario");
    prova("", Stato::Successo, "Documento vuoto");
    finestra.apri(dir.filePath("inesistente.md"));
    verifica(finestra.stato() == Stato::Errore && vista->toPlainText().isEmpty(), "File assente");
}
