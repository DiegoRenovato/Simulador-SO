#include "SimuladorOS.h"
#include "interfaz.h"

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    // Ventana redimensionable (estilo por defecto: barra, minimizar/maximizar y cerrar)
    sf::RenderWindow window(sf::VideoMode({VENTANA_ANCHO, VENTANA_ALTO}), "SIMULADOR OS");
    window.setFramerateLimit(60);
    window.setMinimumSize(sf::Vector2u{800, 490});
    ajustarVista(window);

    sf::Font fuente;
    if (!cargarFuente(fuente)) {
        cerr << "No se pudo cargar ninguna fuente (.ttf).\n";
        return 1;
    }

    // Ciclo del programa: configuración -> simulación -> estadísticas -> (otra vez configuración)
    while (true) {
        // 1) Pantalla de configuración
        Config cfg;
        if (!pantallaConfiguracion(window, fuente, cfg)) break;   // cerraron la ventana o Esc

        // 2) Simulación: corre en su propio hilo; la ventana en el hilo principal
        Control ctl;
        ctl.velocidadSimi = cfg.velocidadSimi;
        Simulador sim(cfg, ctl);
        thread hiloSim([&] { sim.correr(); });

        int desplazaCola = 0;            // primera fila visible de la cola RR
        bool verEstadisticas = false;    // [S] -> estadísticas; cerrar la ventana -> salir del programa

        while (window.isOpen() && !ctl.salir) {
            while (const std::optional event = window.pollEvent()) {
                if (event->is<sf::Event::Closed>()) {
                    ctl.salir = true;
                } else if (event->is<sf::Event::Resized>()) {
                    ajustarVista(window);
                } else if (const auto* r = event->getIf<sf::Event::MouseWheelScrolled>()) {
                    // rueda del ratón: solo cuando el cursor está sobre el panel de la cola
                    sf::Vector2f p = window.mapPixelToCoords(r->position);
                    if (p.x >= COLA_X && p.x <= COLA_X + COLA_ANCHO &&
                        p.y >= COLA_Y && p.y <= COLA_Y + COLA_ALTO)
                        desplazaCola -= (int)(r->delta * 2);   // 2 filas por "clic" de rueda
                } else if (const auto* k = event->getIf<sf::Event::KeyPressed>()) {
                    if (k->code == sf::Keyboard::Key::Up)            desplazaCola -= 1;
                    else if (k->code == sf::Keyboard::Key::Down)     desplazaCola += 1;
                    else if (k->code == sf::Keyboard::Key::PageUp)   desplazaCola -= FILAS_COLA;
                    else if (k->code == sf::Keyboard::Key::PageDown) desplazaCola += FILAS_COLA;
                } else if (const auto* t = event->getIf<sf::Event::TextEntered>()) {
                    switch (t->unicode) {
                        case 'p': case 'P': ctl.pausa = !ctl.pausa.load(); break;
                        case 's': case 'S': verEstadisticas = true; ctl.salir = true; break;
                        case '+': case '=': ctl.velocidadSimi = max(50, ctl.velocidadSimi.load() - 250); break;
                        case '-': case '_': ctl.velocidadSimi = ctl.velocidadSimi.load() + 250; break;
                        default: break;
                    }
                }
            }

            Snapshot snap = sim.obtenerSnapshot();
            int maxDesplaza = max(0, (int)snap.cola.size() - FILAS_COLA);
            desplazaCola = max(0, min(desplazaCola, maxDesplaza));   // evita pasarse de los límites

            sf::Vector2f raton = window.mapPixelToCoords(sf::Mouse::getPosition(window));
        dibujar(window, fuente, snap, desplazaCola, raton);
            window.display();
        }

        ctl.salir = true;
        hiloSim.join();

        if (!verEstadisticas) break;                 // cerraron la ventana durante la simulación

        // 3) Pantalla de estadísticas: true = otra simulación, false = salir
        Estadisticas est = sim.obtenerEstadisticas();
        if (!pantallaEstadisticas(window, fuente, est)) break;
    }

    if (window.isOpen()) window.close();

#ifdef _WIN32
    system("pause");
#endif
    return 0;
}