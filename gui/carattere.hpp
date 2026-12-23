#pragma once

#include <QColor>
#include <QFont>
#include <functional>

class QTextDocument;
class QWidget;

/// Aspetto del documento nella sessione, indipendente dai menu e dall'indice.
class Carattere {
  public:
    /// Usa la famiglia e la dimensione in punti del font e il colore del testo.
    Carattere(const QFont &font, const QColor &colore);
    /// Applica le proporzioni dei titoli senza modificare testo, collegamenti o struttura.
    void applica(QTextDocument &documento) const;
    /// Colore del testo e dei marcatori degli elenchi.
    [[nodiscard]] QColor colore() const {
        return m_colore;
    }
    /// Apre il dialogo senza bloccare il ciclo degli eventi e notifica solo le scelte confermate.
    static void scegli(QWidget *genitore, const Carattere &iniziale,
                       std::function<void(const Carattere &)> conferma);

  private:
    QFont m_font;
    QColor m_colore;
};

/// Rende gli apici e i pedici espliciti del documento Markdown fuori dal codice.
void formattaIndici(QTextDocument &documento);
