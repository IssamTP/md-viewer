#pragma once
#include "carattere.hpp"
#include "stato.hpp"
#include <QMainWindow>
#include <optional>

class QLabel;
class QTreeWidget;
class QAction;
class QTextBrowser;

/// Lettore Markdown di sola lettura.
class Finestra final : public QMainWindow {
  public:
    /// Prepara una finestra vuota nello stato Pronto.
    Finestra();
    /// Sostituisce il contenuto. In caso di errore svuota la vista e indica il motivo.
    void apri(const QString &percorso);
    /// Visualizza il contenuto UTF-8 già letto, identificato dal nome indicato.
    void apriDati(const QString &nome, const QByteArray &dati);
    /// Rimuove il documento e ripristina lo stato Pronto.
    void chiudiDocumento();
    /// Restituisce lo stato dell'ultimo tentativo di apertura.
    [[nodiscard]] Stato stato() const {
        return m_stato;
    }

  protected:
    void dragEnterEvent(QDragEnterEvent *evento) override;
    void dropEvent(QDropEvent *evento) override;

  private:
    void aggiorna(Stato stato, const QString &percorso, const QString &motivo);
    void preparaIndice();
    void verificaAggiornamenti();
    void aggiornaIndice();
    std::optional<Carattere> m_carattere;
    QTextBrowser *m_vista;
    QTreeWidget *m_indice = nullptr;
    QAction *m_azioneIndice = nullptr;
    QLabel *m_percorso;
    QLabel *m_icona;
    Stato m_stato = Stato::Pronto;
};
