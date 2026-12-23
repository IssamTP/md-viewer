#pragma once
#include <string_view>

/// Esito della lettura e delle verifiche sul documento.
enum class Stato { Pronto, Successo, Avviso, Errore };

/// Riconosce i blocchi di diagrammi mostrati come codice anziché disegnati.
constexpr bool diagramma(std::string_view linguaggio) {
    return linguaggio == "mermaid" || linguaggio == "plantuml" || linguaggio == "graphviz";
}
