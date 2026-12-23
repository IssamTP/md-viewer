#include "carattere.hpp"
#include "lingua.hpp"
#include <QColorDialog>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFontComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QTextBlock>
#include <QTextBrowser>
#include <QVBoxLayout>
#include <memory>
#include <tuple>

Carattere::Carattere(const QFont &font, const QColor &colore) : m_font(font), m_colore(colore) {
}

void Carattere::applica(QTextDocument &documento) const {
    QTextCursor cursore(&documento);
    cursore.beginEditBlock();
    documento.setDefaultFont(m_font);
    for (auto blocco = documento.begin(); blocco.isValid(); blocco = blocco.next()) {
        const int livello = blocco.blockFormat().headingLevel();
        const qreal fattore = livello >= 1 && livello <= 6 ? 1.0 + (6 - livello) / 10.0 : 1.0;
        if (livello > 0) {
            cursore.setPosition(blocco.position());
            auto stile = blocco.blockFormat();
            if (blocco != documento.begin()) {
                stile.setTopMargin(m_font.pointSizeF() * 1.25);
            }
            stile.setBottomMargin(m_font.pointSizeF() * 0.6);
            cursore.setBlockFormat(stile);
        }
        // Memorizza gli intervalli prima di cambiare la formattazione dei frammenti.
        QList<QTextCursor> intervalli;
        for (auto it = blocco.begin(); !it.atEnd(); ++it) {
            const auto frammento = it.fragment();
            if (frammento.charFormat().isImageFormat()) {
                continue;
            }
            cursore.setPosition(frammento.position());
            cursore.setPosition(frammento.position() + frammento.length(), QTextCursor::KeepAnchor);
            intervalli.append(cursore);
        }
        for (auto &parte : intervalli) {
            auto formato = parte.charFormat();
            formato.clearProperty(QTextFormat::FontSizeAdjustment);
            formato.setFontFamilies(m_font.families());
            formato.setFontFixedPitch(m_font.fixedPitch());
            formato.setFontPointSize(m_font.pointSizeF() * fattore);
            formato.setForeground(m_colore);
            if (livello > 0) {
                formato.setFontWeight(QFont::Bold);
            }
            parte.setCharFormat(formato);
        }
    }
    cursore.endEditBlock();
}

void formattaIndici(QTextDocument &documento) {
    static const QRegularExpression tag(R"(<(sup|sub)>([^<>]+)</\1>)",
                                        QRegularExpression::CaseInsensitiveOption);
    QTextCursor cursore(&documento);
    cursore.beginEditBlock();
    for (auto blocco = documento.begin(); blocco.isValid(); blocco = blocco.next()) {
        if (blocco.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage) ||
            !blocco.text().contains('<')) {
            continue;
        }
        QList<std::tuple<int, int, QString, QTextCharFormat>> sostituzioni;
        for (auto it = blocco.begin(); !it.atEnd(); ++it) {
            const auto frammento = it.fragment();
            if (frammento.charFormat().fontFixedPitch()) {
                continue;
            }
            const auto testo = frammento.text();
            auto risultati = tag.globalMatch(testo);
            while (risultati.hasNext()) {
                const auto risultato = risultati.next();
                const int inizio = frammento.position() + risultato.capturedStart();

                auto formato = frammento.charFormat();
                formato.setVerticalAlignment(risultato.captured(1).toLower() == "sup"
                                                 ? QTextCharFormat::AlignSuperScript
                                                 : QTextCharFormat::AlignSubScript);
                sostituzioni.prepend({inizio, static_cast<int>(risultato.capturedLength()),
                                      risultato.captured(2), formato});
            }
        }
        for (const auto &[inizio, lunghezza, testo, formato] : sostituzioni) {
            cursore.setPosition(inizio);
            cursore.setPosition(inizio + lunghezza, QTextCursor::KeepAnchor);
            cursore.insertText(testo, formato);
        }
    }
    cursore.endEditBlock();
}

void Carattere::scegli(QWidget *genitore, const Carattere &iniziale,
                       std::function<void(const Carattere &)> conferma) {
    auto finestra = new QDialog(genitore);
    finestra->setAttribute(Qt::WA_DeleteOnClose);
    finestra->setWindowTitle(traduci("Carattere", "Font"));
    auto layout = new QVBoxLayout(finestra);
    layout->setContentsMargins(18, 18, 18, 16);
    layout->setSpacing(14);
    auto campi = new QFormLayout;
    campi->setSpacing(10);
    auto famiglia = new QFontComboBox;
    famiglia->setCurrentFont(iniziale.m_font);
    auto base = new QSpinBox;
    base->setRange(6, 96);
    base->setSuffix(" pt");
    base->setValue(qRound(iniziale.m_font.pointSizeF()));
    auto colore = new QPushButton;
    colore->setAutoDefault(false);
    campi->addRow(traduci("&Famiglia", "Font &family"), famiglia);
    campi->addRow(traduci("&Dimensione di base", "Base &size"), base);
    campi->addRow(traduci("&Colore del testo", "Text &color"), colore);
    layout->addLayout(campi);
    layout->addWidget(new QLabel(traduci("Anteprima", "Preview")));
    auto anteprima = new QTextBrowser;
    anteprima->setMinimumSize(160, 80);
    finestra->resize(qMin(478, genitore->width()), qMin(452, genitore->height()));
    anteprima->document()->setDocumentMargin(14);
    layout->addWidget(anteprima);
    auto pulsanti = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    pulsanti->button(QDialogButtonBox::Cancel)->setText(traduci("Annulla", "Cancel"));
    layout->addWidget(pulsanti);
    auto scelta = std::make_shared<Carattere>(iniziale);
    const auto aggiorna = [famiglia, base, colore, anteprima, scelta] {
        scelta->m_font = famiglia->currentFont();
        scelta->m_font.setPointSize(base->value());
        QPixmap campione(18, 18);
        campione.fill(scelta->m_colore);
        colore->setIcon(QIcon(campione));
        colore->setText(scelta->m_colore.name().toUpper());
        auto &doc = *anteprima->document();
        doc.setMarkdown(traduci("# Titolo\n\n## Sottotitolo\n\nTesto normale, **grassetto** e "
                                "*corsivo*.\n\nH<sub>2</sub>O e x<sup>2</sup>",
                                "# Heading\n\n## Subheading\n\nRegular, **bold** and *italic* "
                                "text.\n\nH<sub>2</sub>O and x<sup>2</sup>"),
                        QTextDocument::MarkdownNoHTML);
        formattaIndici(doc);
        auto tavolozza = anteprima->palette();
        tavolozza.setColor(QPalette::Text, scelta->m_colore);
        anteprima->setPalette(tavolozza);
        scelta->applica(doc);
        anteprima->moveCursor(QTextCursor::Start);
    };
    QObject::connect(famiglia, &QFontComboBox::currentFontChanged, finestra, aggiorna);
    QObject::connect(base, &QSpinBox::valueChanged, finestra, aggiorna);
    QObject::connect(colore, &QPushButton::clicked, finestra, [finestra, scelta, aggiorna] {
        auto selettore = new QColorDialog(scelta->m_colore, finestra);
        selettore->setAttribute(Qt::WA_DeleteOnClose);
        selettore->setWindowTitle(traduci("Colore del testo", "Text color"));
        QObject::connect(selettore, &QColorDialog::colorSelected, finestra,
                         [scelta, aggiorna](const QColor &nuovo) {
                             scelta->m_colore = nuovo;
                             aggiorna();
                         });
        selettore->open();
    });
    QObject::connect(pulsanti, &QDialogButtonBox::accepted, finestra, &QDialog::accept);
    QObject::connect(pulsanti, &QDialogButtonBox::rejected, finestra, &QDialog::reject);
    QObject::connect(finestra, &QDialog::accepted, genitore, [scelta, conferma] {
        conferma(*scelta);
    });
    aggiorna();
    finestra->open();
}
