#include "finestra.hpp"
#include "aggiornamenti.hpp"
#include "lingua.hpp"
#include "scheda.hpp"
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
#include <QSignalBlocker>
#include <QTabBar>
#include <QTabWidget>
#include <algorithm>
#ifdef Q_OS_WASM
#include <QtGui/private/qwasmlocalfileaccess_p.h>
#include <limits>
#include <memory>
#endif
#include <QStatusBar>
#include <QStringConverter>
#include <QStyle>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextTable>
#include <QTimer>
#include <QToolBar>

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

QStringList trascinati(const QMimeData *dati) {
    QStringList file;
    for (const auto &url : dati->urls()) {
        if (!url.isLocalFile()) {
            return {};
        }
        const auto percorso = url.toLocalFile();
#ifdef Q_OS_WASM
        if (QFileInfo(percorso).absolutePath() != "/qt/tmp") {
            return {};
        }
#endif
        file.append(percorso);
    }
    return file;
}
} // namespace

Finestra::Finestra() : m_schede(new QTabWidget), m_percorso(new Percorso), m_icona(new QLabel) {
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
    auto apriFile =
        file->addAction(traduci("&Apri", "&Open"), QKeySequence::Open, this, &Finestra::scegliFile);
    m_chiudi = file->addAction(traduci("&Chiudi documento", "&Close document"), this,
                               &Finestra::chiudiDocumento);
#ifndef Q_OS_WASM
    m_chiudi->setShortcut(QKeySequence::Close);
    file->addSeparator();
    file->addAction(traduci("&Esci", "E&xit"), QKeySequence::Quit, this, &QWidget::close);
#endif
    auto visualizzazione = menuBar()->addMenu(traduci("&Visualizzazione", "&View"));
    visualizzazione->addAction(m_azioneIndice);
    visualizzazione->addSeparator();
    auto carattere = visualizzazione->addAction(traduci("&Carattere...", "&Font..."), this, [this] {
        auto vista = corrente()->vista();
        const auto iniziale =
            m_carattere.value_or(Carattere(vista->font(), vista->palette().color(QPalette::Text)));
        Carattere::scegli(this, iniziale, [this](const Carattere &scelta) {
            m_carattere = scelta;
            for (int i = 0; i < m_schede->count(); ++i) {
                scheda(i)->applica(scelta);
            }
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
    setCentralWidget(m_schede);
    m_schede->setDocumentMode(true);
    m_schede->setMovable(true);
    m_schede->setTabsClosable(true);
    m_schede->setTabBarAutoHide(true);
    m_schede->setElideMode(Qt::ElideMiddle);
    m_schede->tabBar()->setExpanding(false);
    connect(m_azioneIndice, &QAction::toggled, this, [this](bool visibile) {
        corrente()->mostraIndice(visibile);
    });
    connect(m_schede, &QTabWidget::tabCloseRequested, this, &Finestra::chiudiScheda);
    connect(m_schede, &QTabWidget::currentChanged, this, &Finestra::aggiornaFinestra);
    statusBar()->setSizeGripEnabled(false);
    m_percorso->setTextFormat(Qt::PlainText);
    m_percorso->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    statusBar()->addWidget(m_percorso, 1);
    statusBar()->addPermanentWidget(m_icona);
    nuovaScheda();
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

void Finestra::scegliFile() {
#ifdef Q_OS_WASM
    // Il selettore pubblico Qt 6.8 consente un solo file. L'adattatore WebAssembly
    // legge in sequenza i documenti scelti senza trasferirli a un server.
    using namespace QWasmLocalFileAccess;
    auto file = std::make_shared<std::pair<QString, QByteArray>>();
    openFiles(
        filtro.toStdString(), FileSelectMode::MultipleFiles,
        [](int) {
        },
        [file](uint64_t dimensione, const std::string &nome) -> char * {
            file->first = QFileInfo(QString::fromStdString(nome)).fileName();
            if (dimensione > std::numeric_limits<qsizetype>::max()) {
                return nullptr;
            }
            file->second.resize(static_cast<qsizetype>(dimensione));
            return file->second.data();
        },
        [file, finestra = QPointer<Finestra>(this)] {
            if (finestra) {
                finestra->apriDati(file->first, file->second);
            }
            file->second.clear();
        });
#else
    const auto nomi =
        QFileDialog::getOpenFileNames(this, traduci("Apri Markdown", "Open Markdown files"), {},
                                      filtro + traduci(";;Tutti i file (*)", ";;All files (*)"));
    for (const auto &nome : nomi) {
        apri(nome);
    }
#endif
}

Scheda *Finestra::scheda(int posizione) const {
    return static_cast<Scheda *>(m_schede->widget(posizione));
}

Scheda *Finestra::corrente() const {
    return scheda(m_schede->currentIndex());
}

void Finestra::nuovaScheda() {
    auto pagina = new Scheda;
    auto vista = pagina->vista();
    if (m_carattere) {
        pagina->applica(*m_carattere);
    }
    connect(vista, &QTextBrowser::anchorClicked, this, [this, vista](const QUrl &link) {
        const auto url = vista->document()->baseUrl().resolved(link);
        if (link.toString().startsWith('#')) {
            vista->scrollToAnchor(link.fragment());
        } else if (url.scheme() == "https" || url.scheme() == "http") {
            QDesktopServices::openUrl(url);
#ifndef Q_OS_WASM
        } else if (url.isLocalFile() &&
                   QDir::match({"*.md", "*.markdown", "*.mdown", "*.mkd"}, url.fileName())) {
            apri(url.toLocalFile());
#endif
        }
    });
    m_schede->addTab(pagina, {});
    m_schede->setCurrentWidget(pagina);
}

void Finestra::aggiorna(Stato stato, const QString &percorso, const QString &motivo) {
    corrente()->impostaStato(stato, percorso, motivo);
    const int i = m_schede->currentIndex();
    m_schede->setTabText(i, QFileInfo(percorso).fileName().replace("&", "&&"));
    m_schede->setTabToolTip(i, Qt::convertFromPlainText(QDir::toNativeSeparators(percorso)));
    aggiornaFinestra();
}

void Finestra::aggiornaFinestra() {
    auto pagina = corrente();
    if (!pagina) {
        return;
    }
    const auto stato = pagina->stato();
    const auto percorso = pagina->percorso();
    const auto motivo = pagina->motivo();
    m_stato = stato;
    m_chiudi->setEnabled(stato != Stato::Pronto);
    const QSignalBlocker blocco(m_azioneIndice);
    m_azioneIndice->setEnabled(pagina->haTitoli());
    m_azioneIndice->setChecked(pagina->mostraIndice());
    setWindowTitle(percorso.isEmpty() ? "MD Viewer"
                                      : QFileInfo(percorso).fileName() + " — MD Viewer");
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

void Finestra::chiudiScheda(int posizione) {
    auto pagina = scheda(posizione);
    if (!pagina) {
        return;
    }
    if (m_schede->count() == 1) {
        auto vista = pagina->vista();
        QPointer<QTextDocument> precedente = vista->document();
        vista->setDocument(new Documento(vista));
        delete precedente.data();
        pagina->aggiornaIndice();
        pagina->mostraIndice(true);
        aggiorna(Stato::Pronto, {}, {});
        return;
    }
    m_schede->removeTab(posizione);
    pagina->deleteLater();
}

void Finestra::chiudiDocumento() {
    chiudiScheda(m_schede->currentIndex());
}

void Finestra::errore(const QString &percorso, const QString &motivo) {
    if (m_stato != Stato::Pronto) {
        nuovaScheda();
    }
    aggiorna(Stato::Errore, percorso, motivo);
}

void Finestra::apri(const QString &percorso) {
    const QFileInfo info(percorso);
#ifndef Q_OS_WASM
    for (int i = 0; i < m_schede->count(); ++i) {
        const auto pagina = scheda(i);
        if (pagina->stato() != Stato::Pronto && pagina->stato() != Stato::Errore &&
            pagina->percorso() == info.absoluteFilePath()) {
            m_schede->setCurrentIndex(i);
            return;
        }
    }
#endif
    QFile file(info.absoluteFilePath());
    if (!info.isFile() || !file.open(QIODevice::ReadOnly)) {
        errore(file.fileName(), info.isFile() ? file.errorString()
                                              : traduci("File inesistente o percorso non valido.",
                                                        "File not found or invalid path."));
        return;
    }
    const auto dati = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        errore(file.fileName(), file.errorString());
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
        errore(nome, traduci("Il file contiene dati binari o usa una codifica non supportata.",
                             "The file contains binary data or uses an unsupported encoding."));
        return;
    }
    if (m_stato != Stato::Pronto) {
        nuovaScheda();
    }
    auto vista = corrente()->vista();
    auto documento = new Documento(vista);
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
    QPointer<QTextDocument> precedente = vista->document();
    vista->setDocument(documento);
    delete precedente.data();
    corrente()->aggiornaIndice();
    vista->moveCursor(QTextCursor::Start);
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
    if (!urls.isEmpty() && std::all_of(urls.begin(), urls.end(), [](const QUrl &url) {
            return url.scheme() == "blob";
        })) {
#else
    if (!trascinati(evento->mimeData()).isEmpty()) {
#endif
        evento->acceptProposedAction();
    }
}

void Finestra::dropEvent(QDropEvent *evento) {
    const auto file = trascinati(evento->mimeData());
    if (file.isEmpty()) {
        return;
    }
    for (const auto &nome : file) {
        apri(nome);
#ifdef Q_OS_WASM
        QFile::remove(nome);
#endif
    }
    evento->acceptProposedAction();
}
