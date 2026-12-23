# Convenzioni di MD Viewer

- Usa esclusivamente C++23, con standard obbligatorio ed estensioni del compilatore disabilitate.
- Usa file .hpp per le intestazioni e .cpp per le implementazioni.
- Mantieni privati i dati membro. Usa il prefisso m_ seguito dal nome, senza codificare il tipo nel nome.
- Rappresenta flag e maschere con enum class. Usa std::to_underlying e funzioni constexpr per le conversioni necessarie. Confina i valori numerici di protocollo e database ai rispettivi adattatori.
- Documenta in italiano con Doxygen. Specifica unità, valori assenti ed effetti delle operazioni pubbliche.
- Scrivi una istruzione per riga. Apri la graffa sulla stessa riga e usa sempre le graffe anche con una sola istruzione.
- Mantieni il core indipendente da Qt. Aggiorna i test insieme al codice.
- Applica .clang-format ai sorgenti modificati e verifica la build con CMake e i test con CTest.
