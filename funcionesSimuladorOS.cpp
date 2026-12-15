#include "SimuladorOS.h"

// =====================================================================
//Primer Ajuste
// =====================================================================

string aTexto(const Bloque& b) {
    return "[" + to_string(b.id) + "," + to_string(b.tamano) + "," +
           to_string(b.cuanto) + "]";
}


Memoria::Memoria(int t) : total(t) { bloques.push_back({0, t, 0}); }

// ===================== ALGORITMOS DE COLOCACIÓN ======================
// Primer ajuste: primer hueco donde cabe
Memoria::It Memoria::primerAjuste(int tam) {
    for (It it = bloques.begin(); it != bloques.end(); ++it)
        if (it->esHueco() && it->tamano >= tam) return it;
    return bloques.end();
}

// Mejor ajuste: el hueco más pequeño donde cabe
Memoria::It Memoria::mejorAjuste(int tam) {
    It mejor = bloques.end();
    for (It it = bloques.begin(); it != bloques.end(); ++it)
        if (it->esHueco() && it->tamano >= tam &&
            (mejor == bloques.end() || it->tamano < mejor->tamano))
            mejor = it;
    return mejor;
}

Memoria::It Memoria::combinado(int tam) {
    (void)tam;
    return bloques.end();   // pendiente de implementar
}

Memoria::It Memoria::buscar(int tam, Algoritmo alg) {
    switch (alg) {
        case Algoritmo::PRIMER_AJUSTE: return primerAjuste(tam);
        case Algoritmo::MEJOR_AJUSTE:  return mejorAjuste(tam);
        default:                       return combinado(tam);
    }
}

// Coloca el proceso. Devuelve end() si no cabe.
Memoria::It Memoria::asignar(Bloque p, Algoritmo alg) {
    It h = buscar(p.tamano, alg);
    if (h == bloques.end()) return h;
    int resto = h->tamano - p.tamano;
    if (resto >= SPLIT_MIN) {              // split: proceso + hueco sobrante
        It nuevo = bloques.insert(h, p);
        h->tamano = resto;
        return nuevo;
    }
    p.tamano = h->tamano;                  // sin split: el proceso ocupa todo el hueco
    *h = p;
    return h;
}

// Convierte el bloque en hueco (sin fusionar todavía)
void Memoria::descargar(It it) { it->id = 0; it->cuanto = 0; }

// Fusiona huecos contiguos. true si hubo al menos una fusión.
bool Memoria::condensar() {
    bool hubo = false;
    for (It it = bloques.begin(); it != bloques.end();) {
        It sig = next(it);
        if (sig != bloques.end() && it->esHueco() && sig->esHueco()) {
            it->tamano += sig->tamano;
            bloques.erase(sig);
            hubo = true;
        } else ++it;
    }
    return hubo;
}

int Memoria::ocupado() const {
    int s = 0;
    for (const auto& b : bloques) if (!b.esHueco()) s += b.tamano;
    return s;
}

void Memoria::imprimir() const {
    for (const auto& b : bloques) cout << aTexto(b);
    cout << "\n";
}

// (Ya no se usa con la GUI: la ventana lee el teclado directamente)
void hiloComandos(Control& c) {
    string linea;
    while (!c.salir && getline(cin, linea)) {
        if (linea.empty()) continue;
        switch (linea[0]) {
            case '+': c.velocidadSimi = max(0, c.velocidadSimi.load() - 250); break; // más rápido
            case '-': c.velocidadSimi = c.velocidadSimi.load() + 250;         break; // más lento
            case 'p': case 'P': c.pausa = !c.pausa;                   break;
            case 's': case 'S': c.salir = true;                       break;
        }
    }
    c.salir = true; // EOF o 'q'
}

Simulador::Simulador(Config c, Control& k) : cfg(c), ctl(k), mem(c.memoriaKB) {
    pendiente = generarProceso();
}

Bloque Simulador::generarProceso() {
    uniform_int_distribution<int> t(SPLIT_MIN, min(cfg.tamMaxProceso, cfg.memoriaKB));
    uniform_int_distribution<int> q(1, cfg.cuantoMaxProceso);
    return Bloque{siguienteId++, t(rng), q(rng), ciclo};
}

void Simulador::imprimirCola() const {
    cout << "Lista RR";
    if (colaRR.empty()) cout << " (vacía)";
    for (auto it : colaRR) cout << " " << aTexto(*it);
    cout << "\n";
}

// Paso 1: entrada del proceso pendiente a memoria
void Simulador::entrarProceso() {
    auto it = mem.asignar(pendiente, cfg.alg);
    if (it != mem.bloques.end()) {
        cout << "\nEntra Proceso " << aTexto(*it) << "\n";
        eventos.push_back("Entra Proceso " + aTexto(*it));          // NUEVO
        esperando = false;                                          // NUEVO
        colaRR.push_back(it);          // entra a la cola de listos
        pendiente = generarProceso();
    } else {
        cout << "\nProceso " << aTexto(pendiente)
             << " en espera (no hay hueco suficiente)\n";
        eventos.push_back("Proceso " + aTexto(pendiente) + " en espera (sin hueco)"); // NUEVO
        esperando = true;                                           // NUEVO
    }
    mem.imprimir();
}

// ===================== PLANIFICADOR ROUND ROBIN ======================
// Paso 2: Round Robin - atiende el primero de la cola de listos
void Simulador::planificar() {
    if (colaRR.empty()) {
        cout << "CPU ociosa\n";
        hayEjec = false;                                            // NUEVO
        return;
    }

    auto actual = colaRR.front();      // toma el primero de la cola
    colaRR.pop_front();
    cout << "Atendiendo proceso " << aTexto(*actual) << "\n";
    ejecutando = *actual;              // NUEVO: copia para la interfaz
    hayEjec = true;                    // NUEVO

    int usado = min(cfg.cuantoSistema, actual->cuanto);  // ejecuta un cuanto
    actual->cuanto -= usado;
    unidadesCPU += usado;

    if (actual->cuanto > 0) colaRR.push_back(actual);    // no terminó: regresa al final
    imprimirCola();

    if (actual->cuanto == 0) {                            // terminó
        cout << "Descargando proceso " << aTexto(*actual) << "\n";
        eventos.push_back("Descargando Proceso " + aTexto(*actual));   // NUEVO (antes de descargar)
        terminados++;
        sumaTurnaround += ciclo - actual->creado + 1;
        mem.descargar(actual);        // libera memoria (se vuelve hueco)
        mem.imprimir();
        if (mem.condensar()) {
            cout << "Condensando huecos\n";
            eventos.push_back("Condensando huecos");                   // NUEVO
            mem.imprimir();
        }
    } else {
        mem.imprimir();
    }
}

void Simulador::ejecutarCiclo() {
    lock_guard<mutex> lk(mtx);         // NUEVO: la GUI no lee mientras se modifica
    eventos.clear();                   // NUEVO
    ciclo++;

    entrarProceso();   // 1) memoria
    planificar();      // 2) Round Robin

    double ocup = 100.0 * mem.ocupado() / mem.total;
    sumaOcupacion += ocup;
    ocupacionMax = max(ocup, ocupacionMax);
}

// NUEVO: copia del estado, segura para leer desde otro hilo
Snapshot Simulador::obtenerSnapshot() const {
    lock_guard<mutex> lk(mtx);
    Snapshot s;
    s.ciclo = ciclo;
    s.alg = cfg.alg;
    s.cuantoSistema = cfg.cuantoSistema;
    s.memoriaKB = mem.total;
    s.hayEjecucion = hayEjec;
    s.enEjecucion = ejecutando;
    s.hayEspera = esperando;
    s.enEspera = pendiente;
    s.bloques.assign(mem.bloques.begin(), mem.bloques.end());
    for (auto it : colaRR) s.cola.push_back(*it);
    s.eventos = eventos;
    s.ocupacion = 100.0 * mem.ocupado() / mem.total;
    for (const auto& b : mem.bloques) if (b.esHueco()) s.huecos++;
    s.terminados = terminados;
    s.pausa = ctl.pausa.load();
    s.velocidadMs = ctl.velocidadSimi.load();
    return s;
}

void Simulador::correr() {
    cout << "\nMemoria inicial:\n";
    mem.imprimir();
    while (!ctl.salir) {
        if (ctl.pausa) { this_thread::sleep_for(chrono::milliseconds(100)); continue; }
        ejecutarCiclo();
        int restante = ctl.velocidadSimi;
        while (restante > 0 && !ctl.salir) {   // espera "cortada" para responder rápido
            int paso = min(restante, 50);
            this_thread::sleep_for(chrono::milliseconds(paso));
            restante -= paso;
        }
    }
}

void Simulador::estadisticas() const {
    cout << "╔══════════════════════════════════╗\n";
    cout << "║           Estadisticas           ║\n";
    cout << "╚══════════════════════════════════╝\n";
    cout << fixed << setprecision(2);
    cout << "Ciclos simulados:              " << ciclo << "\n";
    cout << "Procesos atendidos (terminados): " << terminados << "\n";
    cout << "Tiempo medio de atención:      "
         << (terminados ? (double)sumaTurnaround / terminados : 0.0) << " ciclos\n";
    //cout << "Ocupación media de memoria:    "
      //   << (ciclo ? sumaOcupacion / ciclo : 0.0) << " %\n";
    //cout << "Ocupación máxima de memoria:   " << ocupacionMax << " %\n";
    //cout << "Unidades de CPU ejecutadas:    " << unidadesCPU << "\n";
}

string repetir(const string& s, int n) {
    string r;
    r.reserve(s.size() * n);
    for (int i = 0; i < n; ++i) r += s;
    return r;
}

int velocidadAMs(Velocidad v) {
    switch (v) {
        case Velocidad::LENTO:  return 2500;
        case Velocidad::MEDIO:  return 1500;
        case Velocidad::RAPIDO: return 500;
    }
    return 2000; // fallback
}


int leerEntero(const string& msg, int lo, int hi) {
    int v;
    while (true) {
        if(hi == 8)
        cout << msg << ": ";
        else
        //cout << msg << " [" << lo << "-" << hi << "]: ";
        cout << msg << ": ";
        if (cin >> v && v >= lo && v <= hi) return v;
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "  Valor inválido.\n";
    }
}

Config configurar() {
    Config c;
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> distrib(1000, 2500);
    cout << "╔══════════════════════════════════╗\n";
    cout << "║              SIMI OS             ║\n";
    cout << "╚══════════════════════════════════╝\n";
    int m = leerEntero("Tamaño de memoria en MB (1, 4 u 8)", 1, 8);
    while (m != 1 && m != 4 && m != 8) m = leerEntero("Solo 1, 4 u 8 MB", 1, 8);
    c.memoriaKB = m * 1024;
    c.cuantoSistema    = leerEntero("Cuanto del sistema", 1, 100);
    c.tamMaxProceso    = leerEntero("Tamaño máximo de proceso (KB)", SPLIT_MIN, c.memoriaKB);
    c.cuantoMaxProceso = leerEntero("Cuanto máximo por proceso", 1, 1000);
    cout << "Algoritmo: \n1) Primer Ajuste \n2) Mejor Ajuste\n";
    c.alg = (Algoritmo)leerEntero("Elige", 1, 2);
    cout << "Velocidad de Simulación: \n1) Lento \n2) Medio \n3) Rapido \n";
    c.velocidadSimi = velocidadAMs((Velocidad)leerEntero("Elige" , 1, 3));
    cin.ignore(10000, '\n');
    cout << "\nAbriendo ventana... controles: [P] Pausa  [S] Salir  [+/-] Velocidad\n";
    return c;
}