# Prepara una directory statica a partire dal launcher prodotto da Qt.
set(site "${CMAKE_CURRENT_BINARY_DIR}/site")
file(MAKE_DIRECTORY "${site}/licenses")
file(COPY md-viewer.js md-viewer.wasm qtloader.js DESTINATION "${site}")
file(COPY "${CMAKE_CURRENT_LIST_DIR}/md-viewer.png" DESTINATION "${site}")
configure_file("${CMAKE_CURRENT_LIST_DIR}/../LICENSE" "${site}/licenses/MIT.txt" COPYONLY)
configure_file("${CMAKE_CURRENT_LIST_DIR}/../licenses/GPL-3" "${site}/licenses/GPL-3.txt" COPYONLY)
configure_file("$ENV{EMSDK}/upstream/emscripten/LICENSE" "${site}/licenses/Emscripten.txt" COPYONLY)
file(READ md-viewer.html shell)
string(REPLACE "en-us" "it" shell "${shell}")
string(REPLACE "<title>md-viewer</title>"
    "<title>MD Viewer</title><link rel=\"icon\" href=\"md-viewer.png\">" shell "${shell}")
string(REPLACE "qtlogo.svg\" width=\"320\" height=\"200" "md-viewer.png\" width=\"112\" height=\"112" shell "${shell}")
string(REPLACE "Qt for WebAssembly: md-viewer" "MD Viewer" shell "${shell}")
string(REPLACE "Loading..." "Caricamento / Loading…" shell "${shell}")
string(REPLACE "JavaScript is disabled. Please enable JavaScript to use this application."
    "Abilita JavaScript per caricare Qt WebAssembly. Enable JavaScript to load Qt WebAssembly." shell "${shell}")
string(REPLACE "</center>" [=[
        <p>Il documento viene letto sul dispositivo.<br><span lang="en">Your document stays on your device.</span></p>
        <a href="sorgenti.zip">Sorgenti / Source</a> · <a href="licenze.html">Licenze / Licenses</a>
      </center>]=] shell "${shell}")
file(WRITE "${site}/index.html" "${shell}")
file(COPY "${CMAKE_CURRENT_LIST_DIR}/licenze.html" DESTINATION "${site}")
