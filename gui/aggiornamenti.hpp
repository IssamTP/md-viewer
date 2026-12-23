#pragma once

#include <QVersionNumber>

/// Versione numerica più alta fra i rilasci pubblici vX.Y.Z, incluse le anteprime.
/// Restituisce una versione nulla se la risposta non contiene versioni valide.
QVersionNumber ultimaVersione(const QByteArray &risposta);
