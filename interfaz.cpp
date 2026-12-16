#include "interfaz.h"

namespace {

// ======================= Paleta "Invierno" =======================
const sf::Color C_FONDO(234, 242, 248);        // porcelana
const sf::Color C_PANEL(247, 250, 253);        // panel claro
const sf::Color C_PANEL2(201, 220, 232);       // cielo
const sf::Color C_BORDE(138, 169, 196);        // lavanda gris
const sf::Color C_TEXTO(29, 45, 68);           // azul noche
const sf::Color C_TENUE(62, 92, 118);          // pizarra (texto secundario)
const sf::Color C_ACENTO(62, 92, 118);         // pizarra
const sf::Color C_ACENTO_HOVER(82, 112, 138);  // pizarra más clara
const sf::Color C_ACENTO2(232, 121, 74);       // coral (ejecución, CPU, bordes inferiores)
const sf::Color C_SOBRE_ACENTO(234, 242, 248); // texto sobre pizarra o coral
const sf::Color C_HUECO(201, 220, 232);        // huecos de memoria
const sf::Color C_OK(167, 215, 197);           // evento: entra proceso
const sf::Color C_AVISO(246, 194, 139);        // evento: descarga
const sf::Color C_INFO(169, 200, 232);         // evento: condensa
const sf::Color C_ESPERA(240, 160, 125);       // evento: proceso en espera
const sf::Color C_ROJO(196, 64, 64);           // errores y avisos
const sf::Color C_HOVER(214, 229, 239);        // botón con el cursor encima
const sf::Color C_TIP_FONDO(29, 45, 68);       // cuadro de detalle (tooltip)

// std::string (UTF-8) -> sf::String, para que se vean acentos y la ñ
sf::String U(const string& s) { return sf::String::fromUtf8(s.begin(), s.end()); }

void texto(sf::RenderTarget& w, const sf::Font& f, const string& s,
           float x, float y, unsigned tam = 16, sf::Color c = C_TEXTO) {
    sf::Text t(f, U(s), tam);
    t.setFillColor(c);
    t.setPosition({x, y});
    w.draw(t);
}

float anchoTexto(const sf::Font& f, const string& s, unsigned tam) {
    sf::Text t(f, U(s), tam);
    sf::FloatRect b = t.getLocalBounds();
    return b.position.x + b.size.x;
}

void textoCentrado(sf::RenderTarget& w, const sf::Font& f, const string& s,
                   float cx, float y, unsigned tam, sf::Color c) {
    sf::Text t(f, U(s), tam);
    t.setFillColor(c);
    sf::FloatRect b = t.getLocalBounds();
    t.setPosition({cx - b.size.x / 2.f - b.position.x, y});
    w.draw(t);
}

void textoDerecha(sf::RenderTarget& w, const sf::Font& f, const string& s,
                  float xDer, float y, unsigned tam, sf::Color c) {
    texto(w, f, s, xDer - anchoTexto(f, s, tam), y, tam, c);
}

// ======================= Formas básicas =======================
void rect(sf::RenderTarget& w, float x, float y, float ancho, float alto, sf::Color c) {
    sf::RectangleShape r({ancho, alto});
    r.setPosition({x, y});
    r.setFillColor(c);
    w.draw(r);
}

void circulo(sf::RenderTarget& w, float cx, float cy, float radio, sf::Color c) {
    sf::CircleShape s(radio);
    s.setOrigin({radio, radio});
    s.setPosition({cx, cy});
    s.setFillColor(c);
    w.draw(s);
}

// Rectángulo con esquinas redondeadas; el borde (si grosor > 0) queda hacia adentro
void rectRedondo(sf::RenderTarget& w, float x, float y, float ancho, float alto, float r,
                 sf::Color relleno, sf::Color borde = sf::Color::Transparent, float grosor = 0.f) {
    r = min(r, min(ancho, alto) / 2.f);
    const int N = 6;
    const float PI = 3.14159265f;
    const float cx[4] = {x + r, x + ancho - r, x + ancho - r, x + r};
    const float cy[4] = {y + r, y + r, y + alto - r, y + alto - r};
    const float a0[4] = {180.f, 270.f, 0.f, 90.f};
    sf::ConvexShape s;
    s.setPointCount(4 * (N + 1));
    size_t k = 0;
    for (int c = 0; c < 4; ++c)
        for (int i = 0; i <= N; ++i) {
            float a = (a0[c] + 90.f * i / N) * PI / 180.f;
            s.setPoint(k++, {cx[c] + r * std::cos(a), cy[c] + r * std::sin(a)});
        }
    s.setFillColor(relleno);
    if (grosor > 0.f) {
        s.setOutlineColor(borde);
        s.setOutlineThickness(-grosor);
    }
    w.draw(s);
}

// Marco (solo el contorno) dibujado hacia adentro
void marco(sf::RenderTarget& w, float x, float y, float ancho, float alto, float g, sf::Color c) {
    rect(w, x, y, ancho, g, c);
    rect(w, x, y + alto - g, ancho, g, c);
    rect(w, x, y, g, alto, c);
    rect(w, x + ancho - g, y, g, alto, c);
}

// Contorno punteado (para huecos y para "En espera")
void bordePunteado(sf::RenderTarget& w, float x, float y, float ancho, float alto, sf::Color c,
                   float g = 1.5f, float trazo = 6.f, float espacio = 4.f) {
    for (float p = 0; p < ancho; p += trazo + espacio) {
        float l = min(trazo, ancho - p);
        rect(w, x + p, y, l, g, c);
        rect(w, x + p, y + alto - g, l, g, c);
    }
    for (float p = 0; p < alto; p += trazo + espacio) {
        float l = min(trazo, alto - p);
        rect(w, x, y + p, g, l, c);
        rect(w, x + ancho - g, y + p, g, l, c);
    }
}

// ======================= Iconos dibujados con formas =======================
enum class Icono { PLAY, ESPERA, LISTA, MEMORIA, AJUSTES, GRAFICA };

void icono(sf::RenderTarget& w, Icono t, float cx, float cy, sf::Color c, sf::Color fondo) {
    switch (t) {
        case Icono::PLAY: {
            sf::CircleShape tri(6.f, 3);
            tri.setOrigin({6.f, 6.f});
            tri.setRotation(sf::degrees(90.f));
            tri.setPosition({cx + 1.f, cy});
            tri.setFillColor(c);
            w.draw(tri);
            break;
        }
        case Icono::ESPERA:
            circulo(w, cx, cy, 7.f, c);
            circulo(w, cx, cy, 5.2f, fondo);
            rect(w, cx - 0.75f, cy - 4.f, 1.5f, 4.5f, c);
            rect(w, cx - 0.75f, cy - 0.75f, 3.5f, 1.5f, c);
            break;
        case Icono::LISTA:
            for (int i = 0; i < 3; ++i) rect(w, cx - 6.f, cy - 5.f + 4.f * i, 12.f, 2.f, c);
            break;
        case Icono::MEMORIA:
            rect(w, cx - 4.f, cy - 4.f, 8.f, 8.f, c);
            for (int i = 0; i < 3; ++i) {
                rect(w, cx - 7.f, cy - 4.f + 3.f * i, 3.f, 1.5f, c);
                rect(w, cx + 4.f, cy - 4.f + 3.f * i, 3.f, 1.5f, c);
            }
            rect(w, cx - 2.f, cy - 2.f, 4.f, 4.f, fondo);
            break;
        case Icono::AJUSTES: {
            const float py[3] = {-5.f, -1.f, 3.f};
            const float pxs[3] = {-2.f, 3.f, -4.f};
            for (int i = 0; i < 3; ++i) {
                rect(w, cx - 7.f, cy + py[i], 14.f, 1.5f, c);
                circulo(w, cx + pxs[i], cy + py[i] + 0.75f, 2.5f, c);
            }
            break;
        }
        case Icono::GRAFICA: {
            const float hs[3] = {5.f, 10.f, 7.f};
            for (int i = 0; i < 3; ++i) rect(w, cx - 6.f + 5.f * i, cy + 5.f - hs[i], 3.5f, hs[i], c);
            break;
        }
    }
}

// ======================= Paneles =======================
// Panel con borde inferior grueso de color (efecto "relieve" plano)
void panelSimple(sf::RenderTarget& w, float x, float y, float ancho, float alto,
                 sf::Color edge, bool punteado = false) {
    rectRedondo(w, x, y, ancho, alto + 4.f, 10.f, edge);
    rectRedondo(w, x, y, ancho, alto, 10.f, C_PANEL, punteado ? sf::Color::Transparent : C_BORDE, 1.5f);
    if (punteado) bordePunteado(w, x + 1.f, y + 1.f, ancho - 2.f, alto - 2.f, C_BORDE);
}

// Panel con franja de título (32 px) e icono. El contenido empieza en y + 32.
void panelTitulo(sf::RenderTarget& w, const sf::Font& f, float x, float y, float ancho, float alto,
                 const string& titulo, Icono ic, sf::Color edge, sf::Color colIcono, bool punteado = false) {
    panelSimple(w, x, y, ancho, alto, edge, punteado);
    rectRedondo(w, x + 1.5f, y + 1.5f, ancho - 3.f, 28.f, 9.f, C_PANEL2);
    rect(w, x + 1.5f, y + 12.f, ancho - 3.f, 17.5f, C_PANEL2);
    rect(w, x + 1.5f, y + 29.5f, ancho - 3.f, 1.5f, C_BORDE);
    rectRedondo(w, x + 10.f, y + 6.f, 20.f, 20.f, 5.f, colIcono);
    icono(w, ic, x + 20.f, y + 16.f, C_SOBRE_ACENTO, colIcono);
    texto(w, f, titulo, x + 38.f, y + 6.f, 16, C_TEXTO);
}

// Chip / píldora de texto; devuelve la x donde puede empezar el siguiente
float chip(sf::RenderTarget& w, const sf::Font& f, const string& s, float x, float y,
           sf::Color relleno = C_PANEL2, unsigned tam = 14) {
    float ancho = anchoTexto(f, s, tam) + 22.f;
    rectRedondo(w, x, y, ancho, 26.f, 13.f, relleno, C_BORDE, 1.5f);
    texto(w, f, s, x + 11.f, y + 4.f, tam, C_TEXTO);
    return x + ancho + 8.f;
}

// Medidor de segmentos (n cajitas, las primeras llenas según el porcentaje)
void medidor(sf::RenderTarget& w, float x, float y, float ancho, float alto, double pct,
             sf::Color lleno, int n = 20) {
    const float gap = 2.f;
    const float sw = (ancho - gap * (n - 1)) / n;
    const int llenos = (int)std::lround(pct / 100.0 * n);
    for (int i = 0; i < n; ++i)
        rect(w, x + i * (sw + gap), y, sw, alto, i < llenos ? lleno : C_PANEL2);
}

// Tecla de la leyenda (keycap con borde inferior grueso)
float tecla(sf::RenderTarget& w, const sf::Font& f, const string& t, float x, float y) {
    float ancho = max(24.f, anchoTexto(f, t, 13) + 14.f);
    rectRedondo(w, x, y, ancho, 24.f, 5.f, C_BORDE);
    rectRedondo(w, x, y, ancho, 22.f, 5.f, C_PANEL, C_BORDE, 1.2f);
    textoCentrado(w, f, t, x + ancho / 2.f, y + 3.f, 13, C_TEXTO);
    return x + ancho + 4.f;
}

float etiquetaTecla(sf::RenderTarget& w, const sf::Font& f, const string& t, float x, float y) {
    texto(w, f, t, x + 4.f, y + 3.f, 13, C_TENUE);
    return x + anchoTexto(f, t, 13) + 26.f;
}

// ======================= Colores y textos =======================
sf::Color colorProceso(int id) {
    static const sf::Color pal[] = {
        {138,169,196}, {111,168,220}, {159,197,232}, {180,167,214},
        {127,196,192}, {242,212,155}, {240,180,143}, {143,184,168}};
    return pal[id % 8];
}

sf::Color colorEvento(const string& ev) {
    if (ev.rfind("Entra", 0) == 0)       return C_OK;
    if (ev.rfind("Descargando", 0) == 0) return C_AVISO;
    if (ev.rfind("Condensando", 0) == 0) return C_INFO;
    return C_ESPERA;                      // "Proceso [...] en espera"
}

string nombreAlgoritmo(Algoritmo a) {
    switch (a) {
        case Algoritmo::PRIMER_AJUSTE: return "Primer ajuste";
        case Algoritmo::MEJOR_AJUSTE:  return "Mejor ajuste";
        default:                       return "Combinado";
    }
}

string num(double v, int dec = 1) {
    ostringstream o; o << fixed << setprecision(dec) << v; return o.str();
}

// ---- Tarjeta de un proceso (En ejecución / En espera) ----
void tarjetaProceso(sf::RenderTarget& w, const sf::Font& f, float x, float y, float alto,
                    const Bloque& b, int cuantoSistema, bool conSegmentos) {
    const float cy = y + alto / 2.f;
    circulo(w, x + 34.f, cy, 22.f, colorProceso(b.id));
    textoCentrado(w, f, to_string(b.id), x + 34.f, cy - 12.f, 18, C_TEXTO);

    texto(w, f, "Tamaño", x + 76.f, cy - 26.f, 13, C_TENUE);
    texto(w, f, to_string(b.tamano) + " KB", x + 76.f, cy - 8.f, 18);

    texto(w, f, conSegmentos ? "Cuanto restante" : "Cuanto", x + 200.f, cy - 26.f, 13, C_TENUE);
    texto(w, f, to_string(b.cuanto), x + 200.f, cy - 8.f, 18);

    if (conSegmentos) {
        const int n = min(b.cuanto, 14);
        const int estaVez = min(cuantoSistema, b.cuanto);   // los que se ejecutan en este ciclo
        for (int i = 0; i < n; ++i)
            rect(w, x + 250.f + 15.f * i, cy - 2.f, 12.f, 12.f, i < estaVez ? C_ACENTO2 : C_ACENTO);
    }
}

// ---- Cuadro de detalle al pasar el cursor sobre la memoria ----
void tooltip(sf::RenderTarget& w, const sf::Font& f, const Snapshot& s, const Bloque& b,
             int kbInicio, sf::Vector2f p) {
    const string rango = to_string(kbInicio) + " - " + to_string(kbInicio + b.tamano - 1) + " KB";
    vector<string> l;
    if (b.esHueco()) {
        l = {"Hueco",
             "Tamaño: " + to_string(b.tamano) + " KB",
             "Dirección: " + rango};
    } else {
        string estado = "En cola";
        if (s.hayEjecucion && b.id == s.enEjecucion.id) {
            estado = "En ejecución";
        } else {
            for (size_t i = 0; i < s.cola.size(); ++i)
                if (s.cola[i].id == b.id) { estado = "En cola, posición " + to_string(i + 1); break; }
        }
        l = {"Proceso " + to_string(b.id),
             "Tamaño: " + to_string(b.tamano) + " KB",
             "Cuanto restante: " + to_string(b.cuanto),
             "Creado en el ciclo " + to_string(b.creado),
             "Dirección: " + rango,
             "Estado: " + estado};
    }

    float maxW = anchoTexto(f, l[0], 16) + 24.f;                   // el título lleva un círculo de color
    for (size_t i = 1; i < l.size(); ++i) maxW = max(maxW, anchoTexto(f, l[i], 14));
    const float tw = maxW + 28.f;
    const float th = 40.f + 20.f * (float)(l.size() - 1);

    float tx = p.x + 16.f, ty = p.y + 18.f;
    if (tx + tw > 1092.f) tx = p.x - tw - 12.f;
    if (ty + th > 664.f)  ty = p.y - th - 12.f;
    tx = max(tx, 4.f);
    ty = max(ty, 4.f);

    rectRedondo(w, tx, ty, tw, th, 8.f, C_TIP_FONDO);
    circulo(w, tx + 20.f, ty + 20.f, 6.f, b.esHueco() ? C_HUECO : colorProceso(b.id));
    texto(w, f, l[0], tx + 34.f, ty + 10.f, 16, C_FONDO);
    for (size_t i = 1; i < l.size(); ++i)
        texto(w, f, l[i], tx + 14.f, ty + 36.f + 20.f * (float)(i - 1), 14, C_PANEL2);
}

bool dentro(sf::Vector2f p, float x, float y, float ancho, float alto) {
    return p.x >= x && p.x <= x + ancho && p.y >= y && p.y <= y + alto;
}

// Botón pequeño (opciones de la configuración)
void boton(sf::RenderTarget& w, const sf::Font& f, const string& txt,
           float x, float y, float ancho, float alto, bool activo, bool hover, unsigned tam = 16) {
    sf::Color fondo = activo ? C_ACENTO : (hover ? C_HOVER : C_PANEL2);
    sf::Color borde = activo ? C_ACENTO : (hover ? C_ACENTO : C_BORDE);
    rectRedondo(w, x, y, ancho, alto, 8.f, fondo, borde, 1.5f);
    textoCentrado(w, f, txt, x + ancho / 2.f, y + alto / 2.f - tam * 0.7f, tam,
                  activo ? C_SOBRE_ACENTO : C_TEXTO);
}

// Botón grande con borde inferior grueso
void botonGrande(sf::RenderTarget& w, const sf::Font& f, const string& txt,
                 float x, float y, float ancho, float alto, bool primario, bool hover, unsigned tam = 17) {
    rectRedondo(w, x, y, ancho, alto + 4.f, 10.f, primario ? C_ACENTO2 : C_BORDE);
    sf::Color fondo = primario ? (hover ? C_ACENTO_HOVER : C_ACENTO) : (hover ? C_HOVER : C_PANEL2);
    rectRedondo(w, x, y, ancho, alto, 10.f, fondo, primario ? C_ACENTO : C_BORDE, 1.5f);
    textoCentrado(w, f, txt, x + ancho / 2.f, y + alto / 2.f - tam * 0.7f, tam,
                  primario ? C_SOBRE_ACENTO : C_TEXTO);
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

// =====================================================================
//  Pantalla de simulación
// =====================================================================
void dibujar(sf::RenderTarget& w, const sf::Font& f, const Snapshot& s, int desplazaCola, sf::Vector2f raton) {
    w.clear(C_FONDO);

    // ============ 1) Encabezado ============
    panelSimple(w, 10, 10, 1080, 64, C_ACENTO);
    rectRedondo(w, 22, 20, 44, 44, 10, C_ACENTO);
    textoCentrado(w, f, "SO", 44, 30, 20, C_SOBRE_ACENTO);
    texto(w, f, "Simulador OS", 78, 17, 20);
    texto(w, f, "Round Robin", 78, 44, 13, C_TENUE);

    float cx = 300;
    cx = chip(w, f, "Ciclo " + to_string(s.ciclo), cx, 29);
    cx = chip(w, f, nombreAlgoritmo(s.alg), cx, 29);
    cx = chip(w, f, "Cuanto " + to_string(s.cuantoSistema), cx, 29);
    chip(w, f, "Memoria " + to_string(s.memoriaKB) + " KB", cx, 29);

    const string estado = s.pausa ? "Pausa" : "Corriendo";
    const float anchoEstado = anchoTexto(f, estado, 14) + 22.f;
    const string vel = "Vel " + to_string(s.velocidadMs) + " ms";
    const float anchoVel = anchoTexto(f, vel, 14) + 22.f;
    chip(w, f, estado, 1082.f - anchoEstado, 29, s.pausa ? C_AVISO : C_OK);
    chip(w, f, vel, 1082.f - anchoEstado - 8.f - anchoVel, 29);

    // ============ 2) Eventos del ciclo ============
    {
        float ex = 12;
        for (const string& ev : s.eventos) ex = chip(w, f, ev, ex, 86, colorEvento(ev));
        if (s.eventos.empty()) texto(w, f, "Sin eventos en este ciclo", 14, 90, 14, C_TENUE);
    }

    // ============ 3) En ejecución / En espera ============
    panelTitulo(w, f, 10, 124, 530, 110, "En ejecución", Icono::PLAY, C_ACENTO2, C_ACENTO2);
    if (s.hayEjecucion) tarjetaProceso(w, f, 10, 156, 78, s.enEjecucion, s.cuantoSistema, true);
    else                texto(w, f, "CPU ociosa", 30, 184, 16, C_TENUE);

    panelTitulo(w, f, 10, 248, 530, 92, "En espera (sin hueco)", Icono::ESPERA, C_BORDE, C_TENUE, true);
    if (s.hayEspera) tarjetaProceso(w, f, 10, 280, 58, s.enEspera, s.cuantoSistema, false);
    else             texto(w, f, "Ninguno: hay hueco para el siguiente proceso", 30, 300, 14, C_TENUE);

    // ============ 4) Cola Round Robin (con scroll) ============
    {
        const float x = COLA_X, y = COLA_Y;
        const int total = (int)s.cola.size();
        const int inicio = max(0, min(desplazaCola, max(0, total - FILAS_COLA)));
        const int fin = min(total, inicio + FILAS_COLA);

        panelTitulo(w, f, x, y, COLA_ANCHO, COLA_ALTO, "Cola Round Robin", Icono::LISTA, C_ACENTO, C_ACENTO);
        const string cuenta = total > FILAS_COLA
            ? to_string(inicio + 1) + "-" + to_string(fin) + " de " + to_string(total)
            : to_string(total) + (total == 1 ? " proceso" : " procesos");
        textoDerecha(w, f, cuenta, x + COLA_ANCHO - 16.f, y + 8.f, 14, C_TENUE);

        texto(w, f, "Pos",    x + 36.f,  y + 38.f, 13, C_TENUE);
        texto(w, f, "ID",     x + 86.f,  y + 38.f, 13, C_TENUE);
        texto(w, f, "Tamaño", x + 160.f, y + 38.f, 13, C_TENUE);
        texto(w, f, "Cuanto", x + 330.f, y + 38.f, 13, C_TENUE);

        for (int i = inicio; i < fin; ++i) {
            const float fy = y + 60.f + 22.f * (i - inicio);
            const Bloque& b = s.cola[i];
            if (i == 0) {
                rectRedondo(w, x + 8.f, fy - 2.f, COLA_ANCHO - 34.f, 22.f, 6.f, C_PANEL2);
                texto(w, f, "siguiente", x + 400.f, fy + 1.f, 13, C_TENUE);
            }
            circulo(w, x + 22.f, fy + 9.f, 5.f, colorProceso(b.id));
            texto(w, f, to_string(i + 1),            x + 36.f,  fy, 16);
            texto(w, f, to_string(b.id),             x + 86.f,  fy, 16);
            texto(w, f, to_string(b.tamano) + " KB", x + 160.f, fy, 16);
            texto(w, f, to_string(b.cuanto),         x + 330.f, fy, 16);
        }
        if (total == 0) texto(w, f, "(vacía)", x + 22.f, y + 60.f, 16, C_TENUE);

        // barra de scroll (solo si no caben todos)
        if (total > FILAS_COLA) {
            const float pistaX = x + COLA_ANCHO - 18.f, pistaY = y + 60.f;
            const float pistaH = 22.f * FILAS_COLA;
            rectRedondo(w, pistaX, pistaY, 6.f, pistaH, 3.f, C_PANEL2);
            const float altoPulgar = max(18.f, pistaH * FILAS_COLA / total);
            const float recorrido = pistaH - altoPulgar;
            const float posPulgar = recorrido * inicio / (float)(total - FILAS_COLA);
            rectRedondo(w, pistaX, pistaY + posPulgar, 6.f, altoPulgar, 3.f, C_ACENTO);
        }
    }

    // ============ 5) Memoria ============
    const Bloque* hov = nullptr;   // bloque bajo el cursor (se dibuja su detalle al final)
    int hovKB = 0;
    {
        const float px = 10, py = 356, pw = 1080, ph = 204;
        panelTitulo(w, f, px, py, pw, ph, "Memoria " + to_string(s.memoriaKB) + " KB",
                    Icono::MEMORIA, C_ACENTO, C_ACENTO);
        textoDerecha(w, f, "Cada color es un proceso. Pasa el cursor para ver el detalle.",
                     px + pw - 16.f, py + 8.f, 13, C_TENUE);

        const float bx = 25, by = py + 64, bw = 1050, bh = 60;
        rect(w, bx - 2.f, by - 2.f, bw + 4.f, bh + 4.f, C_BORDE);

        float x = bx;
        int kb = 0;
        float hovX = 0, hovW = 0;
        bool hayEj = false;
        float ejX = 0, ejW = 0;
        for (const Bloque& b : s.bloques) {
            const float ancho = bw * b.tamano / s.memoriaKB;
            rect(w, x, by, ancho, bh, b.esHueco() ? C_HUECO : colorProceso(b.id));
            if (b.esHueco()) {
                if (ancho > 14.f) bordePunteado(w, x + 4.f, by + 4.f, ancho - 8.f, bh - 8.f, C_TENUE);
                if (ancho >= 60.f) textoCentrado(w, f, "Hueco", x + ancho / 2.f, by + bh / 2.f - 10.f, 15, C_TENUE);
            } else if (ancho >= 22.f) {
                textoCentrado(w, f, to_string(b.id), x + ancho / 2.f, by + bh / 2.f - 10.f, 16, C_TEXTO);
            }
            if (x > bx) rect(w, x - 0.75f, by, 1.5f, bh, C_FONDO);   // separador entre bloques

            if (s.hayEjecucion && !b.esHueco() && b.id == s.enEjecucion.id) { hayEj = true; ejX = x; ejW = ancho; }
            if (raton.x >= x && raton.x < x + ancho && raton.y >= by && raton.y <= by + bh) {
                hov = &b; hovX = x; hovW = ancho; hovKB = kb;
            }
            if (ancho >= 36.f)
                textoCentrado(w, f, to_string(b.tamano), x + ancho / 2.f, by + bh + 4.f, 12, C_TENUE);
            x += ancho;
            kb += b.tamano;
        }
        texto(w, f, "0", bx, by + bh + 22.f, 12, C_TENUE);
        textoDerecha(w, f, to_string(s.memoriaKB) + " KB", bx + bw, by + bh + 22.f, 12, C_TENUE);

        // proceso en ejecución: borde coral y marcador "CPU"
        if (hayEj) {
            marco(w, ejX, by, ejW, bh, 3.f, C_ACENTO2);
            const float mc = ejX + ejW / 2.f;
            const float mx = max(bx, min(bx + bw - 44.f, mc - 22.f));
            rectRedondo(w, mx, by - 28.f, 44.f, 18.f, 9.f, C_ACENTO2);
            textoCentrado(w, f, "CPU", mx + 22.f, by - 27.f, 12, C_SOBRE_ACENTO);
            sf::CircleShape tri(5.f, 3);
            tri.setOrigin({5.f, 5.f});
            tri.setRotation(sf::degrees(180.f));
            tri.setPosition({mc, by - 8.f});
            tri.setFillColor(C_ACENTO2);
            w.draw(tri);
        }
        // bloque bajo el cursor: contorno oscuro
        if (hov) marco(w, hovX, by, hovW, bh, 2.f, C_TEXTO);

        // resumen
        texto(w, f, "Ocupación " + num(s.ocupacion) + " %", px + 15.f, py + 170.f, 16);
        medidor(w, px + 190.f, py + 172.f, 220.f, 14.f, s.ocupacion, s.ocupacion > 85 ? C_ROJO : C_ACENTO);
        float chx = px + 440.f;
        chx = chip(w, f, "Huecos " + to_string(s.huecos), chx, py + 166.f);
        chx = chip(w, f, "Terminados " + to_string(s.terminados), chx, py + 166.f);
        chip(w, f, "En cola " + to_string(s.cola.size()), chx, py + 166.f);
    }

    // ============ 6) Leyenda de teclas ============
    {
        const float y = 574;
        panelSimple(w, 10, y, 1080, 62, C_BORDE);
        texto(w, f, "Teclas", 24, y + 14.f, 14, C_TENUE);
        float lx = 96, ly = y + 10.f;
        lx = tecla(w, f, "P", lx, ly);               lx = etiquetaTecla(w, f, "Pausa", lx, ly);
        lx = tecla(w, f, "S", lx, ly);               lx = etiquetaTecla(w, f, "Salir (estadísticas)", lx, ly);
        lx = tecla(w, f, "+", lx, ly);               lx = etiquetaTecla(w, f, "Más rápido", lx, ly);
        lx = tecla(w, f, "-", lx, ly);               lx = etiquetaTecla(w, f, "Más lento", lx, ly);
        lx = tecla(w, f, "↑", lx, ly);
        lx = tecla(w, f, "↓", lx, ly);
        lx = tecla(w, f, "Rueda", lx, ly);           lx = etiquetaTecla(w, f, "Mover cola", lx, ly);
        lx = tecla(w, f, "Re Pág", lx, ly);
        lx = tecla(w, f, "Av Pág", lx, ly);          etiquetaTecla(w, f, "Página", lx, ly);
        texto(w, f, "Pasa el cursor sobre la memoria para ver el detalle de un proceso o de un hueco.",
              96, y + 38.f, 13, C_TENUE);
    }

    // ============ 7) Detalle al pasar el cursor (siempre al final, encima de todo) ============
    if (hov) tooltip(w, f, s, *hov, hovKB, raton);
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
//  Pantalla de configuración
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
    const float Y_MEM = 150.f, Y_ALG = 205.f, Y_VEL = 260.f, Y_CAMPO0 = 330.f, SEP_CAMPO = 55.f;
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

        textoCentrado(w, f, "Simulador OS", VENTANA_ANCHO / 2.f, 20, 36, C_TEXTO);
        textoCentrado(w, f, "Configuración de la simulación", VENTANA_ANCHO / 2.f, 68, 18, C_TENUE);
        panelTitulo(w, f, 150, 105, 800, 490, "Parámetros", Icono::AJUSTES, C_ACENTO, C_ACENTO);

        texto(w, f, "Tamaño de memoria", 175, Y_MEM + 8, 18);
        for (int i = 0; i < 3; ++i) {
            float x = X_OPC + 132.f * i;
            boton(w, f, to_string(MEMS[i]) + " MB", x, Y_MEM, 120, 38, memMB == MEMS[i],
                  dentro(mp, x, Y_MEM, 120, 38), 17);
        }

        texto(w, f, "Algoritmo", 175, Y_ALG + 8, 18);
        const char* nombresAlg[2] = {"Primer ajuste", "Mejor ajuste"};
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

        // separador punteado
        for (float lx = 175; lx < 925; lx += 10.f) rect(w, lx, 312, 6.f, 1.5f, C_BORDE);

        bool parpadeo = std::fmod(reloj.getElapsedTime().asSeconds(), 1.f) < 0.5f;
        for (int i = 0; i < 3; ++i) {
            Campo& c = *campos[i];
            float y = Y_CAMPO0 + SEP_CAMPO * i;
            texto(w, f, c.etiqueta, 175, y + 8, 18);
            boton(w, f, "-", X_OPC, y, 36, 38, false, dentro(mp, X_OPC, y, 36, 38), 20);
            bool falta = intento && c.valor == 0;
            rectRedondo(w, X_OPC + 42.f, y, 130, 38, 7.f, C_FONDO,
                        falta ? C_ROJO : (c.foco ? C_ACENTO : C_BORDE), (falta || c.foco) ? 2.f : 1.5f);
            texto(w, f, c.buffer + ((c.foco && parpadeo) ? "|" : ""), X_OPC + 54.f, y + 8, 18);
            boton(w, f, "+", X_OPC + 178.f, y, 36, 38, false, dentro(mp, X_OPC + 178.f, y, 36, 38), 20);
            texto(w, f, "(entero > 0)", X_OPC + 228.f, y + 11, 14, C_TENUE);
        }

        bool hayCeroAhora = cuantoSis.valor == 0 || tamMax.valor == 0 || cuantoMax.valor == 0;
        if (!hayCeroAhora) intento = false;
        if (reloj.getElapsedTime().asSeconds() < errorHasta)
            textoCentrado(w, f, msgError, VENTANA_ANCHO / 2.f, 487, 15, C_ROJO);
        else if (intento)
            textoCentrado(w, f, "Escribe un valor mayor a 0 en los campos marcados en rojo",
                          VENTANA_ANCHO / 2.f, 487, 15, C_ROJO);

        botonGrande(w, f, "Iniciar simulación", INI_X, INI_Y, INI_W, INI_H, true,
                    dentro(mp, INI_X, INI_Y, INI_W, INI_H), 20);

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
    const float BTN_W = 270.f, BTN_H = 52.f, BTN_Y = 470.f;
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

        textoCentrado(w, f, "Estadísticas de la simulación", VENTANA_ANCHO / 2.f, 24, 32, C_TEXTO);

        // ---- tarjetas con las cifras principales ----
        auto kpi = [&](float x, const string& etiqueta, const string& valor, const string& extra, sf::Color borde) {
            panelSimple(w, x, 84, 188, 100, borde);
            texto(w, f, etiqueta, x + 14.f, 94.f, 14, C_TENUE);
            texto(w, f, valor, x + 14.f, 118.f, 34, C_TEXTO);
            if (!extra.empty()) texto(w, f, extra, x + 14.f, 160.f, 13, C_TENUE);
        };
        kpi(150, "Ciclos simulados",   to_string(e.ciclos),      "",       colorProceso(0));
        kpi(354, "Entraron a memoria", to_string(e.admitidos),   "procesos", colorProceso(1));
        kpi(558, "Terminados",         to_string(e.terminados),  "procesos", colorProceso(2));
        kpi(762, "Atención media",     num(e.tiempoMedio, 2),    "ciclos",   colorProceso(3));

        // ---- memoria y CPU ----
        panelTitulo(w, f, 150, 206, 800, 176, "Memoria y CPU", Icono::MEMORIA, C_ACENTO, C_ACENTO);
        texto(w, f, "Ocupación media", 175, 244, 18);
        textoDerecha(w, f, num(e.ocupMedia, 1) + " %", 925, 244, 18, C_TEXTO);
        medidor(w, 175, 270, 750, 14, e.ocupMedia, C_ACENTO);
        texto(w, f, "Ocupación máxima", 175, 298, 18);
        textoDerecha(w, f, num(e.ocupMax, 1) + " %", 925, 298, 18, C_TEXTO);
        medidor(w, 175, 324, 750, 14, e.ocupMax, C_ACENTO2);
        texto(w, f, "Unidades de CPU ejecutadas", 175, 350, 18);
        textoDerecha(w, f, to_string(e.unidadesCPU), 925, 350, 18, C_TEXTO);

        // ---- configuración usada ----
        float cx = 150;
        cx = chip(w, f, "Memoria " + to_string(e.cfg.memoriaKB) + " KB", cx, 404);
        cx = chip(w, f, nombreAlgoritmo(e.cfg.alg), cx, 404);
        cx = chip(w, f, "Cuanto sistema " + to_string(e.cfg.cuantoSistema), cx, 404);
        cx = chip(w, f, "Tamaño máx. " + to_string(e.cfg.tamMaxProceso) + " KB", cx, 404);
        chip(w, f, "Cuanto máx. " + to_string(e.cfg.cuantoMaxProceso), cx, 404);

        botonGrande(w, f, "Nueva simulación (Enter)", BTN1_X, BTN_Y, BTN_W, BTN_H, true,
                    dentro(mp, BTN1_X, BTN_Y, BTN_W, BTN_H));
        botonGrande(w, f, "Salir del programa (Esc)", BTN2_X, BTN_Y, BTN_W, BTN_H, false,
                    dentro(mp, BTN2_X, BTN_Y, BTN_W, BTN_H));

        textoCentrado(w, f, "Enter: nueva simulación   |   Esc: salir del programa",
                      VENTANA_ANCHO / 2.f, 548, 14, C_TENUE);

        w.display();
    }
    return false;
}