#include "finestra.hpp"
#include <QApplication>
#include <QFileOpenEvent>
#include <QIcon>

class Applicazione final : public QApplication {
  public:
    using QApplication::QApplication;
    Finestra &finestra() {
        return m_finestra;
    }

  protected:
    bool event(QEvent *evento) override {
        if (evento->type() == QEvent::FileOpen) {
            m_finestra.apri(static_cast<QFileOpenEvent *>(evento)->file());
            return true;
        }
        return QApplication::event(evento);
    }

  private:
    Finestra m_finestra;
};

int main(int argc, char **argv) {
#ifdef Q_OS_WASM
    static Applicazione app(argc, argv);
#else
    Applicazione app(argc, argv);
#endif
    QApplication::setDesktopFileName("md-viewer");
    QApplication::setWindowIcon(QIcon::fromTheme("md-viewer", QIcon(":/md-viewer.png")));
#ifdef Q_OS_WASM
    app.finestra().showMaximized();
    return 0;
#else
    const auto argomenti = app.arguments();
    if (argomenti.size() > 1) {
        app.finestra().apri(argomenti.at(1));
    }
    app.finestra().show();
    return app.exec();
#endif
}
