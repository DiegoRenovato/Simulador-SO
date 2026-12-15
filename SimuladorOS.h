#ifndef SIMULADOROS_H
#define SIMULADOROS_H

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <bits/stdc++.h>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

struct Bloque {            // Un bloque de memoria: proceso (id>0) o hueco (id==0)
    int id;
    int tamano;            // KB
    int cuanto;            // cuanto RESTANTE del proceso (0 en huecos)
    int creado = 0;        // ciclo en que se generó (para estadísticas)
    bool esHueco() const { return id == 0; }
};

enum class Algoritmo { PRIMER_AJUSTE = 1, MEJOR_AJUSTE = 2, COMBINADO = 3 };
enum class Velocidad {LENTO = 1, MEDIO = 2, RAPIDO = 3};

struct Config {
    int memoriaKB = 4096;      // 1024, 4096 u 8192
    int cuantoSistema = 2;     // Cuanto del sistema (Round Robin)
    int tamMaxProceso = 600;   // Tamaño máximo de un proceso (KB)
    int cuantoMaxProceso = 10; // Cuanto máximo que puede pedir un proceso
    Algoritmo alg = Algoritmo::PRIMER_AJUSTE;
    int velocidadSimi = 1000;      // Velocidad inicial
};

// ---- NUEVO: resultados de una simulación (pantalla de estadísticas) ----
struct Estadisticas {
    Config cfg;                 // configuración con la que se simuló
    int ciclos = 0;
    int admitidos = 0;          // procesos que lograron entrar a memoria
    int terminados = 0;
    double tiempoMedio = 0;     // ciclos desde la creación hasta terminar
    double ocupMedia = 0;       // % de ocupación de memoria promedio
    double ocupMax = 0;         // % de ocupación máxima
    int unidadesCPU = 0;        // unidades de cuanto realmente ejecutadas
};

// ---- NUEVO: copia del estado que usa la interfaz para dibujar ----
struct Snapshot {
    int ciclo = 0;
    Algoritmo alg = Algoritmo::PRIMER_AJUSTE;
    int cuantoSistema = 0;
    int memoriaKB = 0;
    bool hayEjecucion = false;
    Bloque enEjecucion{0, 0, 0};
    bool hayEspera = false;
    Bloque enEspera{0, 0, 0};
    vector<Bloque> bloques;       // memoria completa (procesos y huecos)
    vector<Bloque> cola;          // cola Round Robin (siguiente -> último)
    vector<string> eventos;       // eventos del último ciclo
    double ocupacion = 0;         // %
    int huecos = 0;
    int terminados = 0;
    bool pausa = false;
    int velocidadMs = 0;
};

string aTexto(const Bloque& b);

class Memoria {
public:
    using It = list<Bloque>::iterator;
    list<Bloque> bloques;
    int total;

    explicit Memoria(int t);

    It primerAjuste(int tam);              // primer hueco donde cabe
    It mejorAjuste(int tam);               // hueco más pequeño donde cabe
    It combinado(int tam);                 // primer ajuste + mejor ajuste
    It buscar(int tam, Algoritmo alg);     // despacha al algoritmo elegido

    It asignar(Bloque p, Algoritmo alg);   // coloca (con split); end() si no cabe
    void descargar(It it);                 // bloque -> hueco
    bool condensar();                      // fusiona huecos contiguos
    int ocupado() const;
    void imprimir() const;
};

struct Control {
    atomic<int>  velocidadSimi{1000};
    atomic<bool> pausa{false};
    atomic<bool> salir{false};
};

void hiloComandos(Control& c);   // ya no se usa con la GUI (el teclado lo lee la ventana)

class Simulador {
    Config cfg;
    Control& ctl;
    Memoria mem;
    deque<Memoria::It> colaRR;   // Cola Round Robin (iteradores a bloques)
    Bloque pendiente;            // Siempre hay un proceso listo para entrar
    int siguienteId = 1;
    int ciclo = 0;
    mt19937 rng{random_device{}()};

    // ---- NUEVO: estado para la interfaz ----
    mutable mutex mtx;               // protege todo el estado de la simulación
    vector<string> eventos;          // eventos del ciclo actual
    bool hayEjec = false;            // hubo un proceso en ejecución este ciclo
    Bloque ejecutando{0, 0, 0};      // copia del proceso atendido (antes de ejecutar)
    bool esperando = false;          // el proceso pendiente no cupo

    // Estadísticas
    int terminados = 0;
    long long sumaTurnaround = 0;    // ciclos desde creación hasta terminar
    double sumaOcupacion = 0;        // % de ocupación acumulado por ciclo
    double ocupacionMax = 0;
    int unidadesCPU = 0;             // unidades de cuanto realmente ejecutadas

    Bloque generarProceso();
    void imprimirCola() const;
    void entrarProceso();            // paso 1 del ciclo: entrada a memoria
    void planificar();               // paso 2 del ciclo: Round Robin

public:
    Simulador(Config c, Control& k);
    void ejecutarCiclo();
    void correr();
    void estadisticas() const;          // versión de consola (ya no se usa con la GUI)
    Estadisticas obtenerEstadisticas() const;   // NUEVO: para la pantalla de estadísticas
    Snapshot obtenerSnapshot() const;   // NUEVO: lo llama el hilo de la ventana
};

string repetir(const string& s, int n);
int velocidadAMs(Velocidad);

#endif