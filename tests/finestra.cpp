#include "finestra.hpp"
#include "aggiornamenti.hpp"
#include <QApplication>
#include <QDialog>
#include <QFile>
#include <QLabel>
#include <QLocale>
#include <QMenuBar>
#include <QPointer>
#include <QScrollBar>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextBrowser>
#include <QToolBar>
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
        verifica(menu.at(1)->text() == (italiano ? "&Visualizzazione" : "&View") &&
                     menu.at(1)->menu()->actions().first()->text() ==
                         (italiano ? "&Indice" : "&Contents") &&
                     menu.at(1)->menu()->actions().last()->text() ==
                         (italiano ? "&Carattere..." : "&Font..."),
                 "Menu visualizzazione localizzato");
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
    verifica(finestra.menuBar()->actions().size() == 3, "Menu");
    auto barra = finestra.findChild<QToolBar *>();
    verifica(barra && barra->toolButtonStyle() == Qt::ToolButtonIconOnly &&
                 !finestra.menuBar()->cornerWidget(),
             "Toolbar solo icone");
    const auto azioni = barra->actions();
    const auto menu = finestra.menuBar()->actions();
    verifica(azioni.size() == 4 && azioni.first() == menu.first()->menu()->actions().first() &&
                 azioni.at(1)->isSeparator() && menu.at(1)->menu()->actions().size() == 3 &&
                 azioni.last() == menu.at(1)->menu()->actions().first() &&
                 menu.at(1)->menu()->actions().at(1)->isSeparator() &&
                 azioni.at(2) == menu.at(1)->menu()->actions().last(),
             "Azioni condivise fra menu e toolbar");
    finestra.apriDati("Apici.md",
                      "x<sup>2</sup> e H<sub>2</sub>O\n\n`<sup>2</sup>`\n\n```\n<sub>2</sub>\n```");
    verifica(vista->toPlainText().startsWith("x2 e H2O") &&
                 vista->toPlainText().contains("<sup>2</sup>") &&
                 vista->toPlainText().contains("<sub>2</sub>"),
             "Apici e pedici, salvo nel codice");
    auto formato = [vista](int posizione) {
        QTextCursor cursore(vista->document());
        cursore.setPosition(posizione + 1);
        return cursore.charFormat();
    };
    verifica(formato(1).verticalAlignment() == QTextCharFormat::AlignSuperScript &&
                 formato(6).verticalAlignment() == QTextCharFormat::AlignSubScript,
             "Allineamento verticale");
    finestra.chiudiDocumento();
    finestra.apriDati("Titoli.md", "# Titolo\n\n## Secondo\n\n**Testo** e *corsivo*");
    const auto originale = formato(0);
    const auto cambia = [&](bool conferma) {
        azioni.at(2)->trigger();
        auto dialogo = qobject_cast<QDialog *>(app.activeModalWidget());
        verifica(dialogo != nullptr, "Dialogo carattere");
        dialogo->findChild<QSpinBox *>()->setValue(20);
        dialogo->done(conferma ? QDialog::Accepted : QDialog::Rejected);
    };
    cambia(false);
    verifica(formato(0) == originale, "Annulla lascia invariato il documento");
    cambia(true);
    verifica(formato(0).fontPointSize() == 30 && formato(7).fontPointSize() == 28 &&
                 formato(15).fontPointSize() == 20 && formato(15).fontWeight() == QFont::Bold &&
                 formato(23).fontItalic(),
             "Dimensioni e enfasi");
    Carattere stile(QFont("Serif", 12), QColor("#213951"));
    stile.applica(*vista->document());
    verifica(formato(0).fontPointSize() == 18 &&
                 formato(15).foreground().color() == stile.colore() &&
                 formato(15).fontFamilies().toStringList().contains("Serif"),
             "Famiglia e colore comuni");
    finestra.chiudiDocumento();
    finestra.apriDati("Prova.md", "# Titolo\n\nTesto locale");
    verifica(finestra.stato() == Stato::Successo && vista->toPlainText().contains("Testo locale"),
             "Apertura da memoria");
    verifica(formato(0).fontPointSize() == 30, "Scelta mantenuta al cambio del documento");
    finestra.chiudiDocumento();
    verifica(finestra.stato() == Stato::Pronto && vista->toPlainText().isEmpty(),
             "Chiusura documento");
    const auto indice = finestra.findChild<QTreeWidget *>();
    for (auto azione : azioni) {
        if (!azione->isSeparator()) {
            verifica(!azione->icon().isNull() && azione->isIconVisibleInMenu() &&
                         !azione->toolTip().isEmpty(),
                     "Icona condivisa e suggerimento");
        }
    }
    auto pulsante = qobject_cast<QToolButton *>(barra->widgetForAction(azioni.last()));
    verifica(!azioni.last()->isEnabled() && azioni.last()->shortcut() == QKeySequence(Qt::Key_F9),
             "Indice disabilitato senza titoli e F9 conservato");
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
    azioni.last()->trigger();
    verifica(pulsante->isChecked() && indice->isVisible(), "Mostra indice");
    finestra.chiudiDocumento();
    finestra.apriDati("Prova.md", "Senza titoli");
    verifica(indice->isHidden() && indice->topLevelItemCount() == 0, "Sostituzione documento");
    const auto percorso = dir.filePath("Caffè e tè.md");
    auto prova = [&](const QByteArray &testo, Stato atteso, const char *nome) {
        QFile file(percorso);
        verifica(file.open(QIODevice::WriteOnly) && file.write(testo) == testo.size(), "Scrittura");
        file.close();
        finestra.chiudiDocumento();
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
    finestra.chiudiDocumento();
    finestra.apri(dir.filePath("inesistente.md"));
    verifica(finestra.stato() == Stato::Errore && vista->toPlainText().isEmpty(), "File assente");
    auto schede = finestra.findChild<QTabWidget *>();
    auto chiudi = menu.first()->menu()->actions().at(1);
    chiudi->trigger();
    verifica(schede && !chiudi->isEnabled() && schede->tabBar()->isHidden(),
             "Nessuna scheda attiva");
    prova("# Prima\n\n" + lungo + lungo, Stato::Successo, "Prima scheda");
    azioni.last()->trigger();
    app.processEvents();
    vista->verticalScrollBar()->setValue(120);
    const auto posizione = vista->verticalScrollBar()->value();
    finestra.apriDati("Caffè e tè.md", "# Seconda\n\n![foto](assente.png)");
    app.processEvents();
    verifica(schede->count() == 2 && schede->tabBar()->isVisible() && schede->currentIndex() == 1 &&
                 finestra.stato() == Stato::Avviso && azioni.last()->isChecked() &&
                 schede->currentWidget()->findChild<QTreeWidget *>()->topLevelItem(0)->text(0) ==
                     "Seconda",
             "Documenti omonimi indipendenti");
    schede->tabBar()->moveTab(1, 0);
    finestra.apri(percorso);
    app.processEvents();
    verifica(schede->count() == 2 && schede->currentIndex() == 1 &&
                 finestra.stato() == Stato::Successo && !azioni.last()->isChecked() &&
                 posizione > 0 && vista->verticalScrollBar()->value() == posizione &&
                 finestra.statusBar()->findChildren<QLabel *>().first()->text().endsWith(
                     QDir::toNativeSeparators(percorso)),
             "Ritorno alla posizione di lettura dopo il riordino");
    finestra.apri(dir.filePath("assente.md"));
    verifica(finestra.stato() == Stato::Errore && schede->count() == 3, "Errore isolato");
    schede->tabCloseRequested(1);
    verifica(finestra.stato() == Stato::Errore && schede->count() == 2,
             "Chiusura scheda in secondo piano");
    chiudi->trigger();
    verifica(finestra.stato() == Stato::Avviso && schede->tabBar()->isHidden(),
             "Ripristino avviso");
    chiudi->trigger();
    verifica(finestra.stato() == Stato::Pronto && !chiudi->isEnabled(),
             "Chiusura ultimo documento");
}
