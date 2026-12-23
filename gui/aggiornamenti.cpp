#include "aggiornamenti.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

QVersionNumber ultimaVersione(const QByteArray &risposta) {
    QVersionNumber ultima;
    const auto rilasci = QJsonDocument::fromJson(risposta).array();
    for (const auto &valore : rilasci) {
        const auto rilascio = valore.toObject();
        auto tag = rilascio.value("tag_name").toString();
        if (rilascio.value("draft").toBool() || !tag.startsWith('v')) {
            continue;
        }
        tag.remove(0, 1);
        const auto versione = QVersionNumber::fromString(tag);
        if (versione.segmentCount() == 3 && versione.toString() == tag && versione > ultima) {
            ultima = versione;
        }
    }
    return ultima;
}
