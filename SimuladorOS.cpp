#include "SimuladorOS.h"
#include "interfaz.h"

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    // 1) Configuración por consola (igual que antes)
    Config cfg = configurar();
    Control ctl;
    ctl.velocidadSimi = cfg.velocidadSimi;
    Simulador sim(cfg, ctl);

    sf::Font fuente;
    if (!cargarFuente(fuente)) {
        cerr << "No se pudo cargar ninguna fuente (.ttf).\n";
        return 1;
    }

    // 2) La simulación corre en su propio hilo; la ventana en el hilo principal
    thread hiloSim([&] { sim.correr(); });

    sf::RenderWindow window(sf::VideoMode({VENTANA_ANCHO, VENTANA_ALTO}), "SIMI OS",
                            sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);

    int desplazaCola = 0;   // primera fila visible de la cola RR

    while (window.isOpen() && !ctl.salir) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                ctl.salir = true;
            } else if (const auto* r = event->getIf<sf::Event::MouseWheelScrolled>()) {
                // rueda del ratón: solo cuando el cursor está sobre el panel de la cola
                float mx = (float)r->position.x, my = (float)r->position.y;
                if (mx >= COLA_X && mx <= COLA_X + COLA_ANCHO &&
                    my >= COLA_Y && my <= COLA_Y + COLA_ALTO)
                    desplazaCola -= (int)(r->delta * 2);   // 2 filas por "clic" de rueda
            } else if (const auto* k = event->getIf<sf::Event::KeyPressed>()) {
                // alternativa con teclado
                if (k->code == sf::Keyboard::Key::Up)        desplazaCola -= 1;
                else if (k->code == sf::Keyboard::Key::Down) desplazaCola += 1;
                else if (k->code == sf::Keyboard::Key::PageUp)   desplazaCola -= FILAS_COLA;
                else if (k->code == sf::Keyboard::Key::PageDown) desplazaCola += FILAS_COLA;
            } else if (const auto* t = event->getIf<sf::Event::TextEntered>()) {
                switch (t->unicode) {
                    case 'p': case 'P': ctl.pausa = !ctl.pausa.load(); break;
                    case 's': case 'S': ctl.salir = true; break;
                    case '+': case '=': ctl.velocidadSimi = max(50, ctl.velocidadSimi.load() - 250); break;
                    case '-': case '_': ctl.velocidadSimi = ctl.velocidadSimi.load() + 250; break;
                    default: break;
                }
            }
        }

        Snapshot snap = sim.obtenerSnapshot();
        int maxDesplaza = max(0, (int)snap.cola.size() - FILAS_COLA);
        desplazaCola = max(0, min(desplazaCola, maxDesplaza));   // evita pasarse de los límites

        dibujar(window, fuente, snap, desplazaCola);
        window.display();
    }

    ctl.salir = true;
    if (window.isOpen()) window.close();
    hiloSim.join();
    sim.estadisticas();

#ifdef _WIN32
    system("pause");
#endif
    return 0;
}