#include "finestra.hpp"
#include <QDesktopServices>
#include <QDir>
#include <QDragEnterEvent>
#include <QFileDialog>
#include <QLabel>
#include <QMenuBar>
#include <QMimeData>
#include <QPainter>
#include <QPointer>
#include <QStatusBar>
#include <QStringConverter>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextTable>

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
                problemi << tr("Diagramma %1 mostrato come codice.").arg(lingua);
            }
            for (auto it = blocco.begin(); !it.atEnd(); ++it) {
                const auto formato = it.fragment().charFormat();
                if (formato.isImageFormat()) {
                    auto nome = formato.toImageFormat().name();
                    auto url = baseUrl().resolved(QUrl(nome));
                    if (resource(ImageResource, url).value<QImage>().isNull()) {
                        problemi << tr("Immagine non disponibile: %1").arg(nome.left(180));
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
    auto file = menuBar()->addMenu("&File");
    file->addAction("&Apri", QKeySequence::Open, this, [this] {
#ifdef Q_OS_WASM
        QFileDialog::getOpenFileContent(filtro,
                                        [this](const QString &nome, const QByteArray &dati) {
                                            if (!nome.isEmpty()) {
                                                apriDati(QFileInfo(nome).fileName(), dati);
                                            }
                                        });
#else
        const auto nome =
            QFileDialog::getOpenFileName(this, "Apri Markdown", {}, filtro + ";;Tutti i file (*)");
        if (!nome.isEmpty()) {
            apri(nome);
        }
#endif
    });
    file->addSeparator();
#ifdef Q_OS_WASM
    file->addAction("&Chiudi documento", this, &Finestra::chiudiDocumento);
#else
    file->addAction("&Esci", QKeySequence::Quit, this, &QWidget::close);
#endif
    menuBar()->addMenu("?")->addAction("Informazione su...", this, [] {
        QDesktopServices::openUrl(QUrl(MD_VIEWER_URL));
    });
    setCentralWidget(m_vista);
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

void Finestra::aggiorna(Stato stato, const QString &percorso, const QString &motivo) {
    m_stato = stato;
    const auto nome = QDir::toNativeSeparators(percorso);
    m_percorso->setText(stato == Stato::Pronto ? "Pronto" : "File: " + nome);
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
    setWindowTitle("MD Viewer");
    aggiorna(Stato::Pronto, {}, {});
}

void Finestra::apri(const QString &percorso) {
    const QFileInfo info(percorso);
    QFile file(info.absoluteFilePath());
    auto errore = [&](const QString &motivo) {
        m_vista->clear();
        setWindowTitle("MD Viewer");
        aggiorna(Stato::Errore, file.fileName(), motivo);
    };
    if (!info.isFile() || !file.open(QIODevice::ReadOnly)) {
        errore(info.isFile() ? file.errorString() : "File inesistente o percorso non valido.");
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
                 "Il file contiene dati binari o usa una codifica non supportata.");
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
    auto problemi = documento->avvisi();
    if (decodifica.hasError()) {
        problemi.prepend("Alcuni caratteri non sono validi in UTF-8.");
    }
    QPointer<QTextDocument> precedente = m_vista->document();
    m_vista->setDocument(documento);
    delete precedente.data();
    m_vista->moveCursor(QTextCursor::Start);
    setWindowTitle(info.fileName() + " — MD Viewer");
    if (problemi.isEmpty()) {
        aggiorna(Stato::Successo, nome, "Documento visualizzato correttamente.");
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
