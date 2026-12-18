/**
 * Editor GD 1.0
 * -------------
 * Convierte el editor de niveles de Geometry Dash 2.2091 en uno que se
 * parece al de la version 1.0:
 *
 *  - La barra de objetos solo tiene los objetos de la 1.0 (4 paginas).
 *  - No se puede copiar, pegar ni duplicar.
 *  - Solo giros de 90 grados (nada de 45 grados ni giro libre).
 *  - Solo movimiento de 1 bloque (nada de medio bloque, ni pasos pequenos).
 *  - Sin movimiento libre, sin escalar, sin grupos, sin capas, sin enlaces,
 *    sin test dentro del editor.
 *
 * El mod no anade ningun fondo, musica ni recurso nuevo.
 */
#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

namespace {

    // Como en la captura de la 1.0: 6 columnas x 2 filas por pagina.
    constexpr int COLUMNAS = 6;
    constexpr int FILAS = 2;
    constexpr int POR_PAGINA = COLUMNAS * FILAS;

    // Objetos del editor de la 1.0 (numeros de objeto del juego).
    // Cada lista es una pagina de la barra de objetos.
    const std::vector<std::vector<int>>& paginas10() {
        static const std::vector<std::vector<int>> paginas = {
            // Pagina 1: bloques, pinchos, losa y pad amarillo
            //  1-7  = los 7 bloques
            //  8    = pincho
            //  39   = pincho pequeno
            //  9    = pinchos del suelo (negros)
            //  40   = losa (media altura)
            //  35   = pad amarillo
            {1, 2, 3, 4, 5, 6, 7, 8, 39, 9, 40, 35},

            // Pagina 2: orbe, portales y adornos
            //  36       = orbe amarillo
            //  10, 11   = portales de gravedad (azul / amarillo)
            //  12, 13   = portal del cubo / portal de la nave
            //  15-17    = barras (alta, media, corta)
            //  18-21    = adornos de pinchos (grande a muy pequeno)
            {36, 10, 11, 12, 13, 15, 16, 17, 18, 19, 20, 21},

            // Pagina 3: cadena
            {41},

            // Pagina 4: triggers
            //  22-27 = efectos de entrada (ninguno, abajo, arriba,
            //          izquierda, derecha, pequeno a grande)
            //  29    = fondo (BG)    30 = suelo (Ground)
            //  31    = Start Pos
            //  33    = desactivar estela   32 = activar estela
            {22, 23, 24, 25, 26, 27, 29, 30, 31, 33, 32},
        };
        return paginas;
    }

    void ocultar(CCNode* nodo) {
        if (nodo && nodo->isVisible()) {
            nodo->setVisible(false);
        }
    }

    // Botones de la pestana "Editar" que NO existian en la 1.0:
    // giros de 45 grados, giro libre, ajuste, escalar y sesgar.
    bool etiquetaNoExisteEn10(int etiqueta) {
        return etiqueta >= static_cast<int>(EditCommand::RotateCW45) &&
               etiqueta <= static_cast<int>(EditCommand::Skew);
    }
}

class $modify(Editor10UI, EditorUI) {

    struct Fields {
        // Elementos de la interfaz que se buscan por su ID (los pone el mod Node IDs)
        std::vector<std::string> idsPendientes;
        std::vector<Ref<CCNode>> nodosEncontrados;
        int intentos = 0;
    };

    // ------------------------------------------------------------------
    // Arranque del editor
    // ------------------------------------------------------------------
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) {
            return false;
        }

        // Nada de movimiento libre
        m_freeMoveEnabled = false;

        m_fields->idsPendientes = {
            "playback-menu",        // boton de musica
            "playtest-menu",        // probar el nivel dentro del editor
            "link-menu",            // enlazar objetos
            "layer-menu",           // capas del editor
            "lock-layer-menu",      // bloquear capa
            "lock-layer-button",
            "edit-tools-button",    // herramientas extra
            "grid-controls-button", // cuadricula personalizada
        };

        // Se ejecuta en cada fotograma para que el juego no pueda
        // volver a mostrar los botones que no existian en la 1.0.
        this->schedule(schedule_selector(Editor10UI::mantenerAspecto10));
        return true;
    }

    void mantenerAspecto10(float) {
        // Pestana "Ver" y botones de modo que no existian
        ocultar(m_viewModeBtn);
        ocultar(m_freeMoveBtn);
        ocultar(m_snapBtn);
        ocultar(m_rotateBtn);

        // Izquierda: papelera, ocultar interfaz, musica, test, enlaces
        ocultar(m_trashBtn);
        ocultar(m_hideUIBtn);
        ocultar(m_playbackBtn);
        ocultar(m_playtestBtn);
        ocultar(m_playtestStopBtn);
        ocultar(m_linkBtn);
        ocultar(m_unlinkBtn);
        ocultar(m_enableLinkBtn);

        // Capas
        ocultar(m_layerPlusBtn);
        ocultar(m_goToBaseBtn);
        ocultar(m_layerNextBtn);
        ocultar(m_layerPrevBtn);
        ocultar(m_currentLayerLabel);
        ocultar(m_layerLockSprite);

        // Copiar / pegar / grupos / color HSV / etc.
        ocultar(m_copyPasteBtn);
        ocultar(m_copyBtn);
        ocultar(m_pasteBtn);
        ocultar(m_copyValuesBtn);
        ocultar(m_pasteStateBtn);
        ocultar(m_pasteColorBtn);
        ocultar(m_goToLayerBtn);
        ocultar(m_editGroupBtn);
        ocultar(m_editHSVBtn);
        ocultar(m_editSpecialBtn);

        // Textos informativos nuevos
        ocultar(m_objectInfoLabel);
        ocultar(m_zoomLabel);

        // Las pestanas de categorias (bloques, portales, ...) no existian:
        // en la 1.0 todo estaba en una sola barra con paginas.
        ocultar(m_tabsMenu);

        // Pestana "Editar": quitar los botones de 45 grados, giro libre, escala...
        if (m_editButtonBar && m_editButtonBar->m_buttonArray) {
            for (auto obj : CCArrayExt<CCObject*>(m_editButtonBar->m_buttonArray)) {
                if (auto boton = typeinfo_cast<CCMenuItemSpriteExtra*>(obj)) {
                    if (etiquetaNoExisteEn10(boton->getTag())) {
                        ocultar(boton);
                    }
                }
            }
        }

        // Elementos que se buscan por ID
        auto f = m_fields.self();
        if (!f->idsPendientes.empty() && f->intentos < 300) {
            f->intentos++;
            for (auto it = f->idsPendientes.begin(); it != f->idsPendientes.end();) {
                if (auto nodo = this->getChildByIDRecursive(*it)) {
                    f->nodosEncontrados.emplace_back(nodo);
                    it = f->idsPendientes.erase(it);
                } else {
                    ++it;
                }
            }
        }
        for (auto& nodo : f->nodosEncontrados) {
            ocultar(nodo);
        }
    }

    // ------------------------------------------------------------------
    // Barra de objetos de la 1.0
    // ------------------------------------------------------------------
    void setupCreateMenu() {
        EditorUI::setupCreateMenu();
        this->crearBarra10();
    }

    void crearBarra10() {
        if (!m_createButtonBars || m_createButtonBars->count() == 0) {
            return;
        }
        auto barra = typeinfo_cast<EditButtonBar*>(m_createButtonBars->objectAtIndex(0));
        if (!barra) {
            return;
        }

        auto botones = CCArray::create();
        for (auto const& pagina : paginas10()) {
            int puestos = 0;
            for (int id : pagina) {
                if (auto boton = this->getCreateBtn(id, 4)) {
                    botones->addObject(boton);
                    puestos++;
                }
            }
            // Rellenar la pagina con botones invisibles para que la
            // siguiente categoria empiece en una pagina nueva.
            while (puestos % POR_PAGINA != 0) {
                auto relleno = this->getCreateBtn(1, 4);
                if (!relleno) {
                    break;
                }
                relleno->setVisible(false);
                relleno->setEnabled(false);
                botones->addObject(relleno);
                puestos++;
            }
        }

        barra->loadFromItems(botones, COLUMNAS, FILAS, false);
    }

    // Siempre se usa la primera (y unica) barra de objetos
    void selectBuildTab(int) {
        EditorUI::selectBuildTab(0);
    }

    // ------------------------------------------------------------------
    // Cosas que no existian en la 1.0 (se bloquean)
    // ------------------------------------------------------------------

    // Copiar, pegar, duplicar...
    void onCopy(CCObject*) {}
    void onPaste(CCObject*) {}
    void onDuplicate(CCObject*) {}
    void onCopyState(CCObject*) {}
    void onPasteState(CCObject*) {}
    void onPasteColor(CCObject*) {}
    void doCopyObjects(bool) {}
    void doPasteObjects(bool) {}

    // Movimiento libre, ajuste, giro libre, escalar, transformar
    void toggleFreeMove(CCObject*) {}
    void toggleSnap(CCObject*) {}
    void toggleEnableRotate(CCObject*) {}
    void activateRotationControl(CCObject*) {}
    void activateScaleControl(CCObject*) {}
    void activateTransformControl(CCObject*) {}

    // Grupos, herramientas extra, cuadricula, capas, test, musica
    void editGroup(CCObject*) {}
    void onEditorCommands(CCObject*) {}
    void onGridSizeIndicator(CCObject*) {}
    void onLockLayer(CCObject*) {}
    void onGoToLayer(CCObject*) {}
    void onPlaytest(CCObject*) {}
    void onPlayback(CCObject*) {}

    // Mover: siempre un bloque entero (nada de medio bloque ni pasos pequenos)
    void moveObjectCall(EditCommand comando) {
        int c = static_cast<int>(comando);
        if (c >= 1 && c <= 20) {
            // Los comandos van de 4 en 4: izquierda, derecha, arriba, abajo.
            int direccion = (c - 1) % 4;
            EditorUI::moveObjectCall(static_cast<EditCommand>(
                static_cast<int>(EditCommand::Left) + direccion
            ));
        }
    }

    // Girar / voltear: solo giros de 90 grados y voltear
    void transformObjectCall(EditCommand comando) {
        switch (comando) {
            case EditCommand::FlipX:
            case EditCommand::FlipY:
            case EditCommand::RotateCW:
            case EditCommand::RotateCCW:
                EditorUI::transformObjectCall(comando);
                break;
            default:
                break;
        }
    }
};
