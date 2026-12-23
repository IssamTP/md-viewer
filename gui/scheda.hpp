#pragma once
#include "carattere.hpp"
#include "stato.hpp"
#include <QSplitter>

class QTextBrowser;
class QTreeWidget;

/// Pannelli e stato di lettura di un singolo documento.
class Scheda final : public QSplitter {
  public:
    /// Prepara una vista vuota con indice indipendente.
    Scheda();
    /// Restituisce la vista di sola lettura appartenente alla scheda.
    QTextBrowser *vista() const {
        return m_vista;
    }
    /// Aggiorna i dati da mostrare quando questa scheda è attiva.
    void impostaStato(Stato stato, const QString &percorso, const QString &motivo);
    /// Restituisce l'esito di apertura della scheda.
    Stato stato() const {
        return m_stato;
    }
    /// Percorso locale o nome web, vuoto in assenza di documento.
    QString percorso() const {
        return m_percorso;
    }
    /// Dettaglio associato all'icona della barra di stato.
    QString motivo() const {
        return m_motivo;
    }
    /// Rigenera l'indice solo al caricamento del documento.
    void aggiornaIndice();
    /// Indica se il testo contiene titoli navigabili.
    bool haTitoli() const;
    /// Restituisce la preferenza di visualizzazione dell'indice.
    bool mostraIndice() const {
        return m_mostraIndice;
    }
    /// Mostra il pannello se richiesto e se sono disponibili titoli.
    void mostraIndice(bool visibile);
    /// Applica le preferenze tipografiche della finestra.
    void applica(const Carattere &carattere);

  private:
    QTextBrowser *m_vista;
    QTreeWidget *m_indice;
    Stato m_stato = Stato::Pronto;
    QString m_percorso;
    QString m_motivo;
    bool m_mostraIndice = true;
};
