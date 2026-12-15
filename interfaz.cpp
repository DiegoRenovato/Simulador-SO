#include "interfaz.h"

namespace {

const sf::Color C_FONDO(18, 20, 28);
const sf::Color C_PANEL(28, 32, 44);
const sf::Color C_BORDE(95, 105, 140);
const sf::Color C_TEXTO(230, 230, 235);
const sf::Color C_TENUE(150, 155, 170);
const sf::Color C_ACENTO(255, 210, 80);
const sf::Color C_ROJO(255, 100, 100);
const sf::Color C_HUECO(70, 72, 84);
const sf::Color C_OSCURO(20, 20, 25);
const sf::Color C_BTN(40, 45, 62);              // botón normal
const sf::Color C_BTN_HOVER(55, 62, 85);        // botón con el cursor encima
const sf::Color C_ACENTO_HOVER(255, 225, 120);  // botón "Iniciar" con el cursor encima

// std::string (UTF-8) -> sf::String, para que se vean acentos y la ñ
sf::String U(const string& s) { return sf::String::fromUtf8(s.begin(), s.end()); }

void texto(sf::RenderTarget& w, const sf::Font& f, const string& s,
           float x, float y, unsigned tam = 16, sf::Color c = C_TEXTO) {
    sf::Text t(f, U(s), tam);
    t.setFillColor(c);
    t.setPosition({x, y});
    w.draw(t);
}

void textoCentrado(sf::RenderTarget& w, const sf::Font& f, const string& s,
                   float cx, float y, unsigned tam, sf::Color c) {
    sf::Text t(f, U(s), tam);
    t.setFillColor(c);
    sf::FloatRect b = t.getLocalBounds();
    t.setPosition({cx - b.size.x / 2.f - b.position.x, y});
    w.draw(t);
}

void caja(sf::RenderTarget& w, float x, float y, float ancho, float alto,
          sf::Color relleno = C_PANEL, sf::Color borde = C_BORDE, float grosor = 1.f) {
    sf::RectangleShape r({ancho, alto});
    r.setPosition({x, y});
    r.setFillColor(relleno);
    r.setOutlineColor(borde);
    r.setOutlineThickness(-grosor);   // el borde queda hacia adentro
    w.draw(r);
}

sf::Color colorProceso(int id) {
    static const sf::Color pal[] = {
        {255,173,173}, {255,214,165}, {253,255,182}, {202,255,191}, {155,246,255},
        {160,196,255}, {189,178,255}, {255,198,255}, {220,200,160}, {190,230,210}};
    return pal[id % 10];
}

string nombreAlgoritmo(Algoritmo a) {
    switch (a) {
        case Algoritmo::PRIMER_AJUSTE: return "Primer Ajuste";
        case Algoritmo::MEJOR_AJUSTE:  return "Mejor Ajuste";
        default:                       return "Combinado";
    }
}

string num(double v, int dec = 1) {
    ostringstream o; o << fixed << setprecision(dec) << v; return o.str();
}

// ---- Panel: tabla de un solo proceso (En Ejecución / En Espera) ----
void panelProceso(sf::RenderTarget& w, const sf::Font& f, float x, float y,
                  const string& titulo, bool hay, const Bloque& b, const string& vacio) {
    caja(w, x, y, 530, 110);
    texto(w, f, titulo, x + 15, y + 8, 17, C_ACENTO);
    texto(w, f, "ID",     x + 20,  y + 38, 14, C_TENUE);
    texto(w, f, "Tamaño", x + 130, y + 38, 14, C_TENUE);
    texto(w, f, "Cuanto", x + 290, y + 38, 14, C_TENUE);
    if (hay) {
        texto(w, f, to_string(b.id),              x + 20,  y + 66, 18);
        texto(w, f, to_string(b.tamano) + " KB",  x + 130, y + 66, 18);
        texto(w, f, to_string(b.cuanto),          x + 290, y + 66, 18);
    } else {
        texto(w, f, vacio, x + 20, y + 68, 15, C_TENUE);
    }
}

bool dentro(sf::Vector2f p, float x, float y, float ancho, float alto) {
    return p.x >= x && p.x <= x + ancho && p.y >= y && p.y <= y + alto;
}

void boton(sf::RenderTarget& w, const sf::Font& f, const string& txt,
           float x, float y, float ancho, float alto, bool activo, bool hover, unsigned tam = 16) {
    sf::Color relleno = activo ? C_ACENTO : (hover ? C_BTN_HOVER : C_BTN);
    sf::Color borde   = activo ? C_ACENTO : (hover ? C_ACENTO : C_BORDE);
    caja(w, x, y, ancho, alto, relleno, borde, 1.f);
    textoCentrado(w, f, txt, x + ancho / 2, y + alto / 2 - tam * 0.7f, tam, activo ? C_OSCURO : C_TEXTO);
}

// Campo numérico editable (clic para escribir, o botones - / +). Solo enteros positivos.
struct Campo {
    string etiqueta;
    int valor;          // 0 = sin definir
    int paso;           // cuánto suben/bajan los botones - y +
    string buffer;
    bool foco = false;
};

void confirmar(Campo& c) {
    if (!c.buffer.empty()) c.valor = (int)stol(c.buffer);   // el buffer solo tiene dígitos (máx. 9)
    c.buffer = to_string(c.valor);
    c.foco = false;
}

void moverCampo(Campo& c, int dir) {
    if (c.valor == 0 && dir < 0) return;    // desde 0 no se baja más
    long nuevo = (long)c.valor + (long)dir * c.paso;
    c.valor = (int)max(1L, min(999999999L, nuevo));
    c.buffer = to_string(c.valor);
}

} // namespace

bool cargarFuente(sf::Font& f) {
    const char* rutas[] = {
        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "assets/font.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"};
    for (const char* r : rutas)
        if (f.openFromFile(r)) return true;
    return false;
}

void dibujar(sf::RenderTarget& w, const sf::Font& f, const Snapshot& s, int desplazaCola) {
    w.clear(C_FONDO);

    // ============ 1) Panel de información de la simulación ============
    caja(w, 10, 10, 1080, 80);
    texto(w, f, "SIMULADOR OS", 25, 16, 22, C_ACENTO);
    texto(w, f, "Ciclo: " + to_string(s.ciclo), 320, 18, 18);
    texto(w, f, "Algoritmo: " + nombreAlgoritmo(s.alg), 470, 18, 18);
    texto(w, f, "Cuanto Sistema: " + to_string(s.cuantoSistema), 810, 18, 18);
    if (s.pausa) texto(w, f, "PAUSA", 25, 54, 18, C_ROJO);
    else         texto(w, f, "Corriendo", 25, 54, 18, C_TENUE);
    texto(w, f, "[P] Pausa    [S] Salir    [+/-] Velocidad", 320, 54, 16, C_TENUE);
    texto(w, f, "Vel: " + to_string(s.velocidadMs) + " ms", 810, 54, 16, C_TENUE);

    // ============ 2) Panel de eventos ============
    caja(w, 10, 100, 1080, 72);
    for (size_t i = 0; i < s.eventos.size() && i < 3; ++i)
        texto(w, f, "• " + s.eventos[i], 25, 105 + 21.f * i, 16);
    if (s.eventos.empty()) texto(w, f, "Sin eventos", 25, 105, 16, C_TENUE);

    // ============ 3) Proceso en ejecución / en espera ============
    panelProceso(w, f, 10, 182, "En Ejecución", s.hayEjecucion, s.enEjecucion, "CPU ociosa");
    panelProceso(w, f, 10, 302, "En Espera (sin hueco)", s.hayEspera, s.enEspera, "Ninguno");

    // ============ 4) Cola Round Robin (con scroll) ============
    {
        const float x = COLA_X, y = COLA_Y;
        const int total = (int)s.cola.size();
        const int inicio = max(0, min(desplazaCola, max(0, total - FILAS_COLA)));
        const int fin = min(total, inicio + FILAS_COLA);

        caja(w, x, y, COLA_ANCHO, COLA_ALTO);
        texto(w, f, "Cola Round Robin (siguiente -> último)", x + 15, y + 8, 17, C_ACENTO);
        if (total > FILAS_COLA)
            texto(w, f, to_string(inicio + 1) + "-" + to_string(fin) + " de " + to_string(total),
                  x + 440, y + 10, 14, C_TENUE);
        texto(w, f, "Pos",    x + 20,  y + 38, 14, C_TENUE);
        texto(w, f, "ID",     x + 90,  y + 38, 14, C_TENUE);
        texto(w, f, "Tamaño", x + 180, y + 38, 14, C_TENUE);
        texto(w, f, "Cuanto", x + 330, y + 38, 14, C_TENUE);

        for (int i = inicio; i < fin; ++i) {
            float fy = y + 62 + 22.f * (i - inicio);
            const Bloque& b = s.cola[i];
            texto(w, f, to_string(i + 1),            x + 20,  fy, 16);
            texto(w, f, to_string(b.id),             x + 90,  fy, 16);
            texto(w, f, to_string(b.tamano) + " KB", x + 180, fy, 16);
            texto(w, f, to_string(b.cuanto),         x + 330, fy, 16);
        }
        if (total == 0)
            texto(w, f, "(vacía)", x + 20, y + 62, 16, C_TENUE);

        // barra de scroll (solo si no caben todos)
        if (total > FILAS_COLA) {
            const float pistaX = x + COLA_ANCHO - 18, pistaY = y + 62;
            const float pistaH = 22.f * FILAS_COLA;
            caja(w, pistaX, pistaY, 8, pistaH, C_HUECO, C_HUECO, 0.f);
            float altoPulgar = max(18.f, pistaH * FILAS_COLA / total);
            float recorrido = pistaH - altoPulgar;
            float posPulgar = recorrido * inicio / (float)(total - FILAS_COLA);
            caja(w, pistaX, pistaY + posPulgar, 8, altoPulgar, C_ACENTO, C_ACENTO, 0.f);
        }
    }

    // ============ 5) Memoria ============
    {
        const float px = 10, py = 424;
        caja(w, px, py, 1080, 230);
        texto(w, f, "Memoria (" + to_string(s.memoriaKB) + " KB)", px + 15, py + 8, 17, C_ACENTO);

        const float bx = 25, by = py + 48, bw = 1050, bh = 80;
        float x = bx;
        for (const Bloque& b : s.bloques) {
            float ancho = bw * b.tamano / s.memoriaKB;
            bool actual = s.hayEjecucion && !b.esHueco() && b.id == s.enEjecucion.id;

            sf::Color relleno = b.esHueco() ? C_HUECO : colorProceso(b.id);
            caja(w, x, by, ancho, bh, relleno, actual ? C_ACENTO : C_OSCURO, actual ? 3.f : 1.f);

            if (b.esHueco()) {
                if (ancho >= 60) textoCentrado(w, f, "Hueco", x + ancho / 2, by + bh / 2 - 10, 15, C_TEXTO);
            } else if (ancho >= 22) {
                textoCentrado(w, f, to_string(b.id), x + ancho / 2, by + bh / 2 - 10, 16, C_OSCURO);
            }
            if (ancho >= 36)
                textoCentrado(w, f, to_string(b.tamano), x + ancho / 2, by + bh + 4, 12, C_TENUE);
            x += ancho;
        }
        texto(w, f, "0", bx, by + bh + 22, 12, C_TENUE);
        textoCentrado(w, f, to_string(s.memoriaKB) + " KB", bx + bw - 25, by + bh + 22, 12, C_TENUE);

        texto(w, f, "Ocupación: " + num(s.ocupacion) + " %", px + 15, py + 175, 16);
        texto(w, f, "Huecos: " + to_string(s.huecos), px + 260, py + 175, 16);
        texto(w, f, "Terminados: " + to_string(s.terminados), px + 400, py + 175, 16);
        texto(w, f, "En cola: " + to_string(s.cola.size()), px + 600, py + 175, 16);

        // barra de ocupación
        caja(w, px + 15, py + 202, 500, 14, C_HUECO, C_BORDE, 1.f);
        caja(w, px + 15, py + 202, 500.f * (float)(s.ocupacion / 100.0), 14,
             s.ocupacion > 85 ? C_ROJO : C_ACENTO, C_BORDE, 0.f);
    }
}


void ajustarVista(sf::RenderWindow& w) {
    sf::Vector2u t = w.getSize();
    if (t.x == 0 || t.y == 0) return;
    float ventana = (float)t.x / (float)t.y;
    float logica  = (float)VENTANA_ANCHO / (float)VENTANA_ALTO;
    float vx = 0.f, vy = 0.f, vw = 1.f, vh = 1.f;
    if (ventana > logica) { vw = logica / ventana; vx = (1.f - vw) / 2.f; }   // barras a los lados
    else                  { vh = ventana / logica; vy = (1.f - vh) / 2.f; }   // barras arriba/abajo
    sf::View v(sf::FloatRect({0.f, 0.f}, {(float)VENTANA_ANCHO, (float)VENTANA_ALTO}));
    v.setViewport(sf::FloatRect({vx, vy}, {vw, vh}));
    w.setView(v);
}

// =====================================================================
//  Pantalla de configuración (reemplaza a configurar() de la consola)
// =====================================================================
bool pantallaConfiguracion(sf::RenderWindow& w, const sf::Font& f, Config& cfg) {
    const int MEMS[3] = {1, 4, 8};

    // Se recuerdan los últimos valores para repetir simulaciones sin escribir todo otra vez
    // (la primera vez los campos numéricos empiezan en 0)
    static int sMem = 4, sAlg = 1, sVel = 2, sCS = 0, sTM = 0, sCM = 0;
    int memMB = sMem, alg = sAlg, vel = sVel;   // vel: 1 lento, 2 medio, 3 rápido

    Campo cuantoSis {"Cuanto del sistema",            sCS, 1};
    Campo tamMax    {"Tamaño máximo de proceso (KB)", sTM, 10};
    Campo cuantoMax {"Cuanto máximo por proceso",     sCM, 1};
    Campo* campos[3] = {&cuantoSis, &tamMax, &cuantoMax};
    for (Campo* c : campos) c->buffer = to_string(c->valor);

    const float X_OPC = 520.f;
    const float Y_MEM = 130.f, Y_ALG = 190.f, Y_VEL = 250.f, Y_CAMPO0 = 325.f, SEP_CAMPO = 55.f;
    const float INI_X = 400.f, INI_Y = 515.f, INI_W = 300.f, INI_H = 50.f;

    sf::Clock reloj;
    bool intento = false;       // se intentó iniciar con algún campo en 0
    string msgError;            // aviso temporal al escribir algo que no es un entero
    float errorHasta = 0.f;

    while (w.isOpen()) {
        bool iniciar = false;

        while (const std::optional event = w.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                w.close();
                return false;
            } else if (event->is<sf::Event::Resized>()) {
                ajustarVista(w);
            } else if (const auto* k = event->getIf<sf::Event::KeyPressed>()) {
                if (k->code == sf::Keyboard::Key::Escape) { w.close(); return false; }
            } else if (const auto* t = event->getIf<sf::Event::TextEntered>()) {
                Campo* foco = nullptr;
                for (Campo* c : campos) if (c->foco) foco = c;
                if (t->unicode >= '0' && t->unicode <= '9') {
                    if (foco) {
                        if (foco->buffer.size() < 9) foco->buffer += (char)t->unicode;
                        else { msgError = "Máximo 9 dígitos"; errorHasta = reloj.getElapsedTime().asSeconds() + 2.5f; }
                    }
                } else if (t->unicode == 8) {                       // retroceso
                    if (foco && !foco->buffer.empty()) foco->buffer.pop_back();
                } else if (t->unicode == 13) {                      // Enter
                    if (foco) confirmar(*foco); else iniciar = true;
                } else if (t->unicode >= 32 && foco) {              // '.', ',', '-', letras...
                    msgError = "Solo se permiten números enteros positivos (sin decimales)";
                    errorHasta = reloj.getElapsedTime().asSeconds() + 2.5f;
                }
            } else if (const auto* m = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (m->button != sf::Mouse::Button::Left) continue;
                sf::Vector2f p = w.mapPixelToCoords(m->position);

                for (Campo* c : campos) confirmar(*c);              // valida y quita el foco

                for (int i = 0; i < 3; ++i)
                    if (dentro(p, X_OPC + 132.f * i, Y_MEM, 120, 38)) memMB = MEMS[i];
                for (int i = 0; i < 2; ++i)
                    if (dentro(p, X_OPC + 202.f * i, Y_ALG, 190, 38)) alg = i + 1;
                for (int i = 0; i < 3; ++i)
                    if (dentro(p, X_OPC + 132.f * i, Y_VEL, 120, 38)) vel = i + 1;

                for (int i = 0; i < 3; ++i) {
                    Campo& c = *campos[i];
                    float y = Y_CAMPO0 + SEP_CAMPO * i;
                    if      (dentro(p, X_OPC,         y, 36,  38)) moverCampo(c, -1);
                    else if (dentro(p, X_OPC + 178.f, y, 36,  38)) moverCampo(c, +1);
                    else if (dentro(p, X_OPC + 42.f,  y, 130, 38)) { c.foco = true; c.buffer.clear(); }
                }
                if (dentro(p, INI_X, INI_Y, INI_W, INI_H)) iniciar = true;
            }
        }

        if (iniciar) {
            for (Campo* c : campos) confirmar(*c);
            bool hayCero = false;
            for (Campo* c : campos) if (c->valor == 0) hayCero = true;
            if (hayCero) { intento = true; iniciar = false; }
        }
        if (iniciar) {
            sMem = memMB; sAlg = alg; sVel = vel;
            sCS = cuantoSis.valor; sTM = tamMax.valor; sCM = cuantoMax.valor;

            cfg.memoriaKB        = memMB * 1024;
            cfg.alg              = (Algoritmo)alg;
            cfg.cuantoSistema    = cuantoSis.valor;
            cfg.tamMaxProceso    = tamMax.valor;
            cfg.cuantoMaxProceso = cuantoMax.valor;
            cfg.velocidadSimi    = velocidadAMs((Velocidad)vel);
            return true;
        }

        // ------------------------- dibujo -------------------------
        w.clear(C_FONDO);
        sf::Vector2f mp = w.mapPixelToCoords(sf::Mouse::getPosition(w));

        textoCentrado(w, f, "SIMULADOR OS", VENTANA_ANCHO / 2.f, 22, 38, C_ACENTO);
        textoCentrado(w, f, "Configuración de la simulación", VENTANA_ANCHO / 2.f, 68, 18, C_TENUE);
        caja(w, 150, 105, 800, 490);

        texto(w, f, "Tamaño de memoria", 175, Y_MEM + 8, 18);
        for (int i = 0; i < 3; ++i) {
            float x = X_OPC + 132.f * i;
            boton(w, f, to_string(MEMS[i]) + " MB", x, Y_MEM, 120, 38, memMB == MEMS[i],
                  dentro(mp, x, Y_MEM, 120, 38), 17);
        }

        texto(w, f, "Algoritmo", 175, Y_ALG + 8, 18);
        const char* nombresAlg[2] = {"Primer Ajuste", "Mejor Ajuste"};
        for (int i = 0; i < 2; ++i) {
            float x = X_OPC + 202.f * i;
            boton(w, f, nombresAlg[i], x, Y_ALG, 190, 38, alg == i + 1, dentro(mp, x, Y_ALG, 190, 38), 17);
        }

        texto(w, f, "Velocidad de simulación", 175, Y_VEL + 8, 18);
        const char* nombresVel[3] = {"Lento", "Medio", "Rápido"};
        for (int i = 0; i < 3; ++i) {
            float x = X_OPC + 132.f * i;
            boton(w, f, nombresVel[i], x, Y_VEL, 120, 38, vel == i + 1, dentro(mp, x, Y_VEL, 120, 38), 17);
        }

        bool parpadeo = std::fmod(reloj.getElapsedTime().asSeconds(), 1.f) < 0.5f;
        for (int i = 0; i < 3; ++i) {
            Campo& c = *campos[i];
            float y = Y_CAMPO0 + SEP_CAMPO * i;
            texto(w, f, c.etiqueta, 175, y + 8, 18);
            boton(w, f, "-", X_OPC, y, 36, 38, false, dentro(mp, X_OPC, y, 36, 38), 20);
            bool falta = intento && c.valor == 0;
            caja(w, X_OPC + 42.f, y, 130, 38, C_FONDO,
                 falta ? C_ROJO : (c.foco ? C_ACENTO : C_BORDE), (falta || c.foco) ? 2.f : 1.f);
            texto(w, f, c.buffer + ((c.foco && parpadeo) ? "|" : ""), X_OPC + 54.f, y + 8, 18);
            boton(w, f, "+", X_OPC + 178.f, y, 36, 38, false, dentro(mp, X_OPC + 178.f, y, 36, 38), 20);
            texto(w, f, "(entero > 0)", X_OPC + 228.f, y + 11, 14, C_TENUE);
        }

        bool hayCeroAhora = cuantoSis.valor == 0 || tamMax.valor == 0 || cuantoMax.valor == 0;
        if (!hayCeroAhora) intento = false;
        if (reloj.getElapsedTime().asSeconds() < errorHasta)
            textoCentrado(w, f, msgError, VENTANA_ANCHO / 2.f, 483, 15, C_ROJO);
        else if (intento)
            textoCentrado(w, f, "Escribe un valor mayor a 0 en los campos marcados en rojo",
                          VENTANA_ANCHO / 2.f, 483, 15, C_ROJO);

        bool hoverIni = dentro(mp, INI_X, INI_Y, INI_W, INI_H);
        caja(w, INI_X, INI_Y, INI_W, INI_H, hoverIni ? C_ACENTO_HOVER : C_ACENTO, C_ACENTO, 1.f);
        textoCentrado(w, f, "Iniciar simulación", INI_X + INI_W / 2, INI_Y + 13, 20, C_OSCURO);

        textoCentrado(w, f, "Enter: iniciar   |   Esc: salir   |   Clic en un número para escribirlo",
                      VENTANA_ANCHO / 2.f, 642, 14, C_TENUE);

        w.display();
    }
    return false;
}

// =====================================================================
//  Pantalla de estadísticas (al salir de la simulación con [S])
//  true = nueva simulación (volver a la configuración), false = salir del programa
// =====================================================================
bool pantallaEstadisticas(sf::RenderWindow& w, const sf::Font& f, const Estadisticas& e) {
    const float BTN_W = 270.f, BTN_H = 50.f, BTN_Y = 565.f;
    const float BTN1_X = 265.f, BTN2_X = 565.f;

    while (w.isOpen()) {
        while (const std::optional event = w.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                w.close();
                return false;
            } else if (event->is<sf::Event::Resized>()) {
                ajustarVista(w);
            } else if (const auto* k = event->getIf<sf::Event::KeyPressed>()) {
                if (k->code == sf::Keyboard::Key::Escape) return false;
            } else if (const auto* t = event->getIf<sf::Event::TextEntered>()) {
                // Enter, espacio o C: continuar (se usa TextEntered para que no quede un Enter
                // pendiente que active "Iniciar" en la pantalla de configuración)
                if (t->unicode == 13 || t->unicode == ' ' || t->unicode == 'c' || t->unicode == 'C')
                    return true;
            } else if (const auto* m = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (m->button != sf::Mouse::Button::Left) continue;
                sf::Vector2f p = w.mapPixelToCoords(m->position);
                if (dentro(p, BTN1_X, BTN_Y, BTN_W, BTN_H)) return true;
                if (dentro(p, BTN2_X, BTN_Y, BTN_W, BTN_H)) return false;
            }
        }

        w.clear(C_FONDO);
        sf::Vector2f mp = w.mapPixelToCoords(sf::Mouse::getPosition(w));

        textoCentrado(w, f, "Estadísticas de la simulación", VENTANA_ANCHO / 2.f, 28, 34, C_ACENTO);
        caja(w, 150, 85, 800, 460);

        auto fila = [&](const string& etiqueta, const string& valor, float y) {
            texto(w, f, etiqueta, 190, y, 19, C_TEXTO);
            texto(w, f, valor,    640, y, 19, C_ACENTO);
        };

        texto(w, f, "Resultados", 190, 105, 20, C_ACENTO);
        fila("Ciclos simulados",                to_string(e.ciclos),            145);
        fila("Procesos que entraron a memoria", to_string(e.admitidos),         181);
        fila("Procesos atendidos (terminados)", to_string(e.terminados),        217);
        fila("Tiempo medio de atención",        num(e.tiempoMedio, 2) + " ciclos", 253);

        texto(w, f, "Memoria y CPU", 190, 305, 20, C_ACENTO);
        fila("Ocupación media de memoria",      num(e.ocupMedia, 1) + " %",     345);
        fila("Ocupación máxima de memoria",     num(e.ocupMax, 1) + " %",       381);
        fila("Unidades de CPU ejecutadas",      to_string(e.unidadesCPU),       417);

        texto(w, f, "Configuración usada", 190, 462, 16, C_TENUE);
        texto(w, f, "Memoria: " + to_string(e.cfg.memoriaKB) + " KB   |   Algoritmo: " +
                    nombreAlgoritmo(e.cfg.alg) + "   |   Cuanto sistema: " + to_string(e.cfg.cuantoSistema),
              190, 486, 15, C_TENUE);
        texto(w, f, "Tamaño máx. proceso: " + to_string(e.cfg.tamMaxProceso) + " KB   |   Cuanto máx. proceso: " +
                    to_string(e.cfg.cuantoMaxProceso),
              190, 508, 15, C_TENUE);

        boton(w, f, "Nueva simulación (Enter)", BTN1_X, BTN_Y, BTN_W, BTN_H, true,
              dentro(mp, BTN1_X, BTN_Y, BTN_W, BTN_H), 17);
        boton(w, f, "Salir del programa (Esc)", BTN2_X, BTN_Y, BTN_W, BTN_H, false,
              dentro(mp, BTN2_X, BTN_Y, BTN_W, BTN_H), 17);

        textoCentrado(w, f, "Enter: nueva simulación   |   Esc: salir del programa",
                      VENTANA_ANCHO / 2.f, 632, 14, C_TENUE);

        w.display();
    }
    return false;
}