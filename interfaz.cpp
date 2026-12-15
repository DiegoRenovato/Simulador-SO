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
    texto(w, f, "Vel: " + to_string(s.velocidadMs) + " ms/ciclo", 810, 54, 16, C_TENUE);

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