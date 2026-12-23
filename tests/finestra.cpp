#include "finestra.hpp"
#include <QApplication>
#include <QFile>
#include <QLabel>
#include <QMenuBar>
#include <QPointer>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextBrowser>

namespace {
void verifica(bool condizione, const char *messaggio) {
    if (!condizione) {
        qFatal("%s", messaggio);
    }
}
} // namespace
int main(int argc, char **argv) {
    QApplication app(argc, argv);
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
        "Menu | Azione |\n| --- | --- |\n| File | Apri |\n| ? | Informazione su... |",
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
