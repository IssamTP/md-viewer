#pragma once
#include "carattere.hpp"
#include "stato.hpp"
#include <QMainWindow>
#include <optional>

class QLabel;
class QTabWidget;
class QAction;
class Scheda;

/// Lettore Markdown di sola lettura.
class Finestra final : public QMainWindow {
  public:
    /// Prepara una finestra vuota nello stato Pronto.
    Finestra();
    /// Apre il percorso in una scheda o attiva quella già aperta.
    void apri(const QString &percorso);
    /// Visualizza il contenuto UTF-8 già letto, identificato dal nome indicato.
    void apriDati(const QString &nome, const QByteArray &dati);
    /// Chiude la scheda attiva e torna a Pronto dopo l’ultima.
    void chiudiDocumento();
    /// Restituisce lo stato della scheda corrente.
    [[nodiscard]] Stato stato() const {
        return m_stato;
    }

  protected:
    void dragEnterEvent(QDragEnterEvent *evento) override;
    void dropEvent(QDropEvent *evento) override;

  private:
    void aggiorna(Stato stato, const QString &percorso, const QString &motivo);
    void scegliFile();
    Scheda *scheda(int posizione) const;
    Scheda *corrente() const;
    void nuovaScheda();
    void chiudiScheda(int posizione);
    void errore(const QString &percorso, const QString &motivo);
    void verificaAggiornamenti();
    void aggiornaFinestra();
    std::optional<Carattere> m_carattere;
    QTabWidget *m_schede;
    QAction *m_chiudi = nullptr;
    QAction *m_azioneIndice = nullptr;
    QLabel *m_percorso;
    QLabel *m_icona;
    Stato m_stato = Stato::Pronto;
};
