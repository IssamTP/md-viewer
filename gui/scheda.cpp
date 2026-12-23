#include "scheda.hpp"
#include "lingua.hpp"
#include <QScrollBar>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTreeWidget>
#include <array>

Scheda::Scheda() : QSplitter(Qt::Horizontal), m_vista(new QTextBrowser), m_indice(new QTreeWidget) {
    m_indice->setHeaderHidden(true);
    m_indice->setFrameShape(QFrame::NoFrame);
    m_indice->setIndentation(16);
    m_indice->setUniformRowHeights(true);
    m_indice->setStyleSheet("QTreeView::item { padding: 5px 2px; }");
    m_indice->setAccessibleName(traduci("Indice", "Contents"));
    m_indice->setAcceptDrops(false);
    addWidget(m_indice);
    addWidget(m_vista);
    setChildrenCollapsible(false);
    setStretchFactor(1, 1);
    setSizes({220, 640});
    m_vista->setAcceptDrops(false);
    m_vista->setOpenLinks(false);
    m_vista->setFrameShape(QFrame::NoFrame);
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

void Scheda::aggiornaIndice() {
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
    m_indice->expandAll();
    mostraIndice(m_mostraIndice);
}

bool Scheda::haTitoli() const {
    return m_indice->topLevelItemCount() > 0;
}

void Scheda::mostraIndice(bool visibile) {
    m_mostraIndice = visibile;
    m_indice->setVisible(visibile && haTitoli());
}

void Scheda::impostaStato(Stato stato, const QString &percorso, const QString &motivo) {
    m_stato = stato;
    m_percorso = percorso;
    m_motivo = motivo;
}

void Scheda::applica(const Carattere &carattere) {
    carattere.applica(*m_vista->document());
    auto tavolozza = m_vista->palette();
    tavolozza.setColor(QPalette::Text, carattere.colore());
    m_vista->setPalette(tavolozza);
}
