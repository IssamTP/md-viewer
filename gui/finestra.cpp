#include "finestra.hpp"
#include "aggiornamenti.hpp"
#include "lingua.hpp"
#include <QAction>
#include <QDesktopServices>
#include <QDir>
#include <QDragEnterEvent>
#include <QFileDialog>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPainter>
#include <QPointer>
#include <QPushButton>
#include <QScrollBar>
#include <QSplitter>
#include <QStatusBar>
#include <QStringConverter>
#include <QStyle>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextTable>
#include <QTimer>
#include <QToolBar>
#include <QTreeWidget>
#include <array>

namespace {
const QString filtro = "Markdown (*.md *.markdown *.mdown *.mkd *.MD)";

class Percorso final : public QLabel {
  protected:
    void paintEvent(QPaintEvent *) override {
        QPainter pittore(this);
        pittore.drawText(contentsRect(), Qt::AlignVCenter | Qt::AlignLeft,
                         fontMetrics().elidedText(text(), Qt::ElideMiddle, contentsRect().width()));
    }
};

QPixmap simbolo(Stato stato, qreal scala) {
    QPixmap immagine(qRound(20 * scala), qRound(20 * scala));
    immagine.setDevicePixelRatio(scala);
    immagine.fill(Qt::transparent);
    QPainter p(&immagine);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    if (stato == Stato::Successo) {
        p.setBrush(QColor("#198754"));
        p.drawEllipse(1, 1, 18, 18);
        p.setPen(QPen(Qt::white, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolyline(QPolygon{{5, 10}, {9, 14}, {15, 6}});
    } else if (stato == Stato::Avviso) {
        p.setBrush(QColor("#ffcb36"));
        p.setPen(QColor("#996500"));
        p.drawPolygon(QPolygon{{10, 1}, {19, 18}, {1, 18}});
        p.setPen(QPen(Qt::black, 2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(10, 7, 10, 11);
        p.drawPoint(10, 15);
    } else {
        p.setPen(QPen(QColor("#dc3545"), 3.5, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(4, 4, 16, 16);
        p.drawLine(16, 4, 4, 16);
    }
    return immagine;
}

class Documento final : public QTextDocument {
  public:
    using QTextDocument::QTextDocument;
    /// Verifica le risorse effettivamente citate nel testo, riusando la cache di Qt.
    QStringList avvisi() {
        QStringList problemi;
        for (auto blocco = begin(); blocco.isValid(); blocco = blocco.next()) {
            const auto lingua = blocco.blockFormat()
                                    .stringProperty(QTextFormat::BlockCodeLanguage)
                                    .trimmed()
                                    .toLower();
            if (diagramma(lingua.toStdString())) {
                problemi << traduci("Diagramma %1 mostrato come codice.",
                                    "%1 diagram displayed as code.")
                                .arg(lingua);
            }
            for (auto it = blocco.begin(); !it.atEnd(); ++it) {
                const auto formato = it.fragment().charFormat();
                if (formato.isImageFormat()) {
                    auto nome = formato.toImageFormat().name();
                    auto url = baseUrl().resolved(QUrl(nome));
                    if (resource(ImageResource, url).value<QImage>().isNull()) {
                        problemi << traduci("Immagine non disponibile: %1", "Image unavailable: %1")
                                        .arg(nome.left(180));
                    }
                }
            }
        }
        problemi.removeDuplicates();
        return problemi;
    }

  protected:
    QVariant loadResource(int tipo, const QUrl &url) override {
        if (tipo == ImageResource && url.isLocalFile() && url.host().isEmpty() &&
            QFileInfo(url.toLocalFile()).isFile()) {
            return QImage(url.toLocalFile());
        }
        return QImage();
    }
};

QString trascinato(const QMimeData *dati) {
    const auto urls = dati->urls();
    if (urls.size() != 1 || !urls.first().isLocalFile()) {
        return {};
    }
    return urls.first().toLocalFile();
}
} // namespace

Finestra::Finestra() : m_vista(new QTextBrowser), m_percorso(new Percorso), m_icona(new QLabel) {
#ifdef Q_OS_WASM
    setWindowFlag(Qt::FramelessWindowHint);
#else
    resize(860, 650);
#endif
    setWindowTitle("MD Viewer");
    setAcceptDrops(true);
    m_azioneIndice = new QAction(traduci("&Indice", "&Contents"), this);
    m_azioneIndice->setCheckable(true);
    m_azioneIndice->setChecked(true);
    m_azioneIndice->setShortcut(QKeySequence(Qt::Key_F9));
    m_azioneIndice->setToolTip(
        traduci("Mostra o nascondi l’indice (F9)", "Show or hide contents (F9)"));
    auto file = menuBar()->addMenu("&File");
    auto apriFile = file->addAction(traduci("&Apri", "&Open"), QKeySequence::Open, this, [this] {
#ifdef Q_OS_WASM
        QFileDialog::getOpenFileContent(filtro,
                                        [this](const QString &nome, const QByteArray &dati) {
                                            if (!nome.isEmpty()) {
                                                apriDati(QFileInfo(nome).fileName(), dati);
                                            }
                                        });
#else
        const auto nome =
            QFileDialog::getOpenFileName(this, traduci("Apri Markdown", "Open Markdown file"), {}, filtro + traduci(";;Tutti i file (*)", ";;All files (*)"));
        if (!nome.isEmpty()) {
            apri(nome);
        }
#endif
    });
    file->addSeparator();
#ifdef Q_OS_WASM
    file->addAction(traduci("&Chiudi documento", "&Close document"), this,
                    &Finestra::chiudiDocumento);
#else
    file->addAction(traduci("&Esci", "E&xit"), QKeySequence::Quit, this, &QWidget::close);
#endif
    auto visualizzazione = menuBar()->addMenu(traduci("&Visualizzazione", "&View"));
    visualizzazione->addAction(m_azioneIndice);
    visualizzazione->addSeparator();
    auto carattere = visualizzazione->addAction(traduci("&Carattere...", "&Font..."), this, [this] {
        const auto iniziale = m_carattere.value_or(
            Carattere(m_vista->font(), m_vista->palette().color(QPalette::Text)));
        Carattere::scegli(this, iniziale, [this](const Carattere &scelta) {
            m_carattere = scelta;
            m_carattere->applica(*m_vista->document());
            auto tavolozza = m_vista->palette();
            tavolozza.setColor(QPalette::Text, m_carattere->colore());
            m_vista->setPalette(tavolozza);
        });
    });
    auto barra = addToolBar(traduci("Strumenti", "Tools"));
    barra->setMovable(false);
    barra->setIconSize(QSize(20, 20));
    barra->setToolButtonStyle(Qt::ToolButtonIconOnly);
    apriFile->setIcon(style()->standardIcon(QStyle::SP_DirOpenIcon));
    apriFile->setIconVisibleInMenu(true);
    carattere->setIconVisibleInMenu(true);
    m_azioneIndice->setIconVisibleInMenu(true);
    carattere->setIconText(traduci("Carattere", "Font"));
    QPixmap simboloFont(40, 40);
    simboloFont.setDevicePixelRatio(2);
    simboloFont.fill(Qt::transparent);
    QPainter pittore(&simboloFont);
    pittore.setPen(palette().color(QPalette::ButtonText));
    auto fontIcona = font();
    fontIcona.setPixelSize(15);
    fontIcona.setBold(true);
    pittore.setFont(fontIcona);
    pittore.drawText(QRect(0, 0, 20, 20), Qt::AlignCenter, "Aa");
    pittore.end();
    carattere->setIcon(QIcon(simboloFont));
    QPixmap simboloIndice(40, 40);
    simboloIndice.setDevicePixelRatio(2);
    simboloIndice.fill(Qt::transparent);
    QPainter elenco(&simboloIndice);
    elenco.setRenderHint(QPainter::Antialiasing);
    elenco.setPen(QPen(palette().color(QPalette::ButtonText), 1.7, Qt::SolidLine, Qt::RoundCap));
    for (const int y : {5, 10, 15}) {
        const int x = y == 5 ? 3 : 6;
        elenco.drawPoint(x, y);
        elenco.drawLine(x + 4, y, 17, y);
    }
    elenco.end();
    m_azioneIndice->setIcon(QIcon(simboloIndice));
    barra->addAction(apriFile);
    barra->addSeparator();
    barra->addAction(carattere);
    barra->addAction(m_azioneIndice);
    auto aiuto = menuBar()->addMenu("?");
    aiuto->addAction(traduci("Informazioni su...", "About..."), this, [] {
        QDesktopServices::openUrl(QUrl(MD_VIEWER_URL));
    });
    aiuto->addAction(traduci("Verifica presenza aggiornamenti", "Check for updates"), this,
                     &Finestra::verificaAggiornamenti);
    preparaIndice();
    m_vista->setAcceptDrops(false);
    m_vista->setOpenLinks(false);
    m_vista->setFrameShape(QFrame::NoFrame);
    connect(m_vista, &QTextBrowser::anchorClicked, this, [this](const QUrl &link) {
        const auto url = m_vista->document()->baseUrl().resolved(link);
        if (link.toString().startsWith('#')) {
            m_vista->scrollToAnchor(link.fragment());
        } else if (url.scheme() == "https" || url.scheme() == "http") {
            QDesktopServices::openUrl(url);
#ifndef Q_OS_WASM
        } else if (url.isLocalFile() &&
                   QDir::match({"*.md", "*.markdown", "*.mdown", "*.mkd"}, url.fileName())) {
            apri(url.toLocalFile());
#endif
        }
    });
    statusBar()->setSizeGripEnabled(false);
    m_percorso->setTextFormat(Qt::PlainText);
    m_percorso->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    statusBar()->addWidget(m_percorso, 1);
    statusBar()->addPermanentWidget(m_icona);
    aggiorna(Stato::Pronto, {}, {});
}

void Finestra::verificaAggiornamenti() {
    auto dialogo = new QMessageBox(this);
    dialogo->setAttribute(Qt::WA_DeleteOnClose);
    dialogo->setWindowTitle("MD Viewer");
    dialogo->setTextFormat(Qt::PlainText);
    dialogo->setText(traduci("Verifica aggiornamenti in corso…", "Checking for updates…"));
    auto chiudi = dialogo->addButton(traduci("Chiudi", "Close"), QMessageBox::RejectRole);
    dialogo->setDefaultButton(chiudi);
    dialogo->open();

    auto rete = new QNetworkAccessManager(dialogo);
    QNetworkRequest richiesta(
        QUrl("https://api.github.com/repos/IssamTP/md-viewer/releases?per_page=100"));
#ifndef Q_OS_WASM
    richiesta.setRawHeader("User-Agent", "MD-Viewer/" MD_VIEWER_VERSION);
#endif
    auto risposta = rete->get(richiesta);
    QTimer::singleShot(15000, risposta, [risposta] {
        if (risposta->isRunning()) {
            risposta->abort();
        }
    });
    connect(risposta, &QNetworkReply::finished, dialogo, [dialogo, risposta] {
        const auto attuale = QVersionNumber::fromString(MD_VIEWER_VERSION);
        const auto ultima = risposta->error() == QNetworkReply::NoError
                                ? ultimaVersione(risposta->readAll())
                                : QVersionNumber{};
        risposta->deleteLater();
        QString destinazione = MD_VIEWER_URL "/releases";
        if (ultima.isNull()) {
            dialogo->setText(traduci("Impossibile verificare gli aggiornamenti. Riprova più tardi.",
                                     "Could not check for updates. Please try again later."));
        } else if (ultima > attuale) {
            dialogo->setText(traduci("È disponibile MD Viewer %1.", "MD Viewer %1 is available.")
                                 .arg(ultima.toString()));
            destinazione += "/tag/v" + ultima.toString();
        } else {
            dialogo->setText(
                traduci("Non sono disponibili aggiornamenti.", "No updates available."));
        }
        dialogo->setInformativeText(
            traduci("Versione in uso: %1", "Current version: %1").arg(attuale.toString()));
        auto apri = dialogo->addButton(traduci("Apri su GitHub", "View on GitHub"),
                                       QMessageBox::AcceptRole);
        connect(apri, &QPushButton::clicked, dialogo, [destinazione] {
            QDesktopServices::openUrl(QUrl(destinazione));
        });
    });
}

void Finestra::preparaIndice() {
    auto divisore = new QSplitter(Qt::Horizontal);
    setCentralWidget(divisore);
    m_indice = new QTreeWidget;
    m_indice->setHeaderHidden(true);
    m_indice->setFrameShape(QFrame::NoFrame);
    m_indice->setIndentation(16);
    m_indice->setUniformRowHeights(true);
    m_indice->setStyleSheet("QTreeView::item { padding: 5px 2px; }");
    m_indice->setAccessibleName(traduci("Indice", "Contents"));
    m_indice->setAcceptDrops(false);
    divisore->addWidget(m_indice);
    divisore->addWidget(m_vista);
    divisore->setChildrenCollapsible(false);
    divisore->setStretchFactor(1, 1);
    divisore->setSizes({220, 640});
    connect(m_azioneIndice, &QAction::toggled, m_indice, [this](bool visibile) {
        m_indice->setVisible(visibile && m_indice->topLevelItemCount() > 0);
    });
    const auto vai = [this](QTreeWidgetItem *voce) {
        QTextCursor cursore(m_vista->document());
        cursore.setPosition(voce->data(0, Qt::UserRole).toInt());
        m_vista->setTextCursor(cursore);
        auto barra = m_vista->verticalScrollBar();
        barra->setValue(barra->value() + m_vista->cursorRect(cursore).top() - 12);
    };
    connect(m_indice, &QTreeWidget::itemClicked, this, vai);
    connect(m_indice, &QTreeWidget::itemActivated, this, vai);
    aggiornaIndice();
}

void Finestra::aggiornaIndice() {
    m_indice->clear();
    // Ogni titolo dipende dal titolo precedente di livello superiore più vicino.
    std::array<QTreeWidgetItem *, 7> livelli{};
    livelli[0] = m_indice->invisibleRootItem();
    int ultimo = 0;
    for (auto blocco = m_vista->document()->begin(); blocco.isValid(); blocco = blocco.next()) {
        const int livello = blocco.blockFormat().headingLevel();
        if (livello < 1 || livello > 6) {
            continue;
        }
        const auto titolo = blocco.text().simplified();
        if (titolo.isEmpty()) {
            continue;
        }
        while (ultimo >= livello || !livelli[ultimo]) {
            livelli[ultimo] = nullptr;
            --ultimo;
        }
        auto voce = new QTreeWidgetItem(livelli[ultimo], {titolo});
        voce->setData(0, Qt::UserRole, blocco.position());
        voce->setToolTip(0, Qt::convertFromPlainText(titolo));
        livelli[livello] = voce;
        ultimo = livello;
    }
    const bool presente = m_indice->topLevelItemCount() > 0;
    m_indice->expandAll();
    m_azioneIndice->setEnabled(presente);
    m_indice->setVisible(presente && m_azioneIndice->isChecked());
}

void Finestra::aggiorna(Stato stato, const QString &percorso, const QString &motivo) {
    m_stato = stato;
    const auto nome = QDir::toNativeSeparators(percorso);
    m_percorso->setText(stato == Stato::Pronto ? traduci("Pronto", "Ready") : "File: " + nome);
    m_percorso->setToolTip(nome.toHtmlEscaped());
    m_icona->setVisible(stato != Stato::Pronto);
    if (stato != Stato::Pronto) {
        m_icona->setPixmap(simbolo(stato, devicePixelRatioF()));
        m_icona->setAccessibleName(motivo);
        m_icona->setToolTip(Qt::convertFromPlainText(motivo));
    }
}

void Finestra::chiudiDocumento() {
    m_vista->clear();
    aggiornaIndice();
    setWindowTitle("MD Viewer");
    aggiorna(Stato::Pronto, {}, {});
}

void Finestra::apri(const QString &percorso) {
    const QFileInfo info(percorso);
    QFile file(info.absoluteFilePath());
    auto errore = [&](const QString &motivo) {
        chiudiDocumento();
        aggiorna(Stato::Errore, file.fileName(), motivo);
    };
    if (!info.isFile() || !file.open(QIODevice::ReadOnly)) {
        errore(info.isFile() ? file.errorString()
                             : traduci("File inesistente o percorso non valido.",
                                       "File not found or invalid path."));
        return;
    }
    const auto dati = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        errore(file.errorString());
        return;
    }
#ifdef Q_OS_WASM
    apriDati(info.fileName(), dati);
#else
    apriDati(file.fileName(), dati);
#endif
}

void Finestra::apriDati(const QString &nome, const QByteArray &dati) {
    const QFileInfo info(nome);
    QStringDecoder decodifica(QStringDecoder::Utf8, QStringConverter::Flag::Stateless);
    const QString testo = decodifica(dati);
    if (testo.contains(QChar::Null)) {
        chiudiDocumento();
        aggiorna(Stato::Errore, nome,
                 traduci("Il file contiene dati binari o usa una codifica non supportata.",
                         "The file contains binary data or uses an unsupported encoding."));
        return;
    }
    auto documento = new Documento(m_vista);
    documento->setUndoRedoEnabled(false);
#ifndef Q_OS_WASM
    documento->setBaseUrl(QUrl::fromLocalFile(info.absolutePath() + "/"));
#endif
    documento->setDocumentMargin(20);
    documento->setMarkdown(testo,
                           QTextDocument::MarkdownFeatures(QTextDocument::MarkdownDialectGitHub) |
                               QTextDocument::MarkdownNoHTML);
    for (auto *frame : documento->rootFrame()->childFrames()) {
        auto *tabella = qobject_cast<QTextTable *>(frame);
        if (!tabella) {
            continue;
        }
        auto formato = tabella->format();
        formato.setCellPadding(6);
        formato.setBorderCollapse(false);
        formato.setCellSpacing(0);
        formato.setBorder(1);
        formato.setBorderBrush(palette().mid());
        formato.setBorderStyle(QTextFrameFormat::BorderStyle_Solid);
        formato.setTopMargin(8);
        tabella->setFormat(formato);
        for (int colonna = 0; colonna < tabella->columns(); ++colonna) {
            auto cursore = tabella->cellAt(0, colonna).firstCursorPosition();
            if (cursore.block().text().isEmpty() &&
                cursore.block().next().position() <= tabella->cellAt(0, colonna).lastPosition()) {
                cursore.deleteChar();
            }
            auto blocco = cursore.blockFormat();
            blocco.setTopMargin(0);
            blocco.setBottomMargin(0);
            cursore.setBlockFormat(blocco);
        }
    }
    formattaIndici(*documento);
    if (m_carattere) {
        m_carattere->applica(*documento);
    }
    auto problemi = documento->avvisi();
    if (decodifica.hasError()) {
        problemi.prepend(traduci("Alcuni caratteri non sono validi in UTF-8.",
                                 "Some characters are not valid UTF-8."));
    }
    QPointer<QTextDocument> precedente = m_vista->document();
    m_vista->setDocument(documento);
    delete precedente.data();
    aggiornaIndice();
    m_vista->moveCursor(QTextCursor::Start);
    setWindowTitle(info.fileName() + " — MD Viewer");
    if (problemi.isEmpty()) {
        aggiorna(
            Stato::Successo, nome,
            traduci("Documento visualizzato correttamente.", "Document displayed successfully."));
    } else {
        aggiorna(Stato::Avviso, nome, problemi.join('\n'));
    }
}

void Finestra::dragEnterEvent(QDragEnterEvent *evento) {
#ifdef Q_OS_WASM
    // Qt annuncia i file locali come URL blob prima del rilascio.
    const auto urls = evento->mimeData()->urls();
    if (urls.size() == 1 && urls.constFirst().scheme() == "blob") {
#else
    if (!trascinato(evento->mimeData()).isEmpty()) {
#endif
        evento->acceptProposedAction();
    }
}

void Finestra::dropEvent(QDropEvent *evento) {
    const auto nome = trascinato(evento->mimeData());
    if (!nome.isEmpty()) {
#ifdef Q_OS_WASM
        if (QFileInfo(nome).absolutePath() != "/qt/tmp") {
            return;
        }
#endif
        apri(nome);
#ifdef Q_OS_WASM
        QFile::remove(nome);
#endif
        evento->acceptProposedAction();
    }
}
