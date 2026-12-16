#ifndef INTERFAZ_H
#define INTERFAZ_H

#include "SimuladorOS.h"
#include <SFML/Graphics.hpp>

constexpr unsigned VENTANA_ANCHO = 1100;
constexpr unsigned VENTANA_ALTO  = 670;

// Panel de la cola Round Robin (coordenadas del diseño lógico)
constexpr float COLA_X = 550, COLA_Y = 124, COLA_ANCHO = 540, COLA_ALTO = 216;
constexpr int   FILAS_COLA = 7;   // filas visibles a la vez

bool cargarFuente(sf::Font& f);
void ajustarVista(sf::RenderWindow& w);   // mantiene la proporción al redimensionar la ventana
// raton = posición del cursor en coordenadas del diseño (para el detalle al pasar sobre la memoria)
void dibujar(sf::RenderTarget& w, const sf::Font& f, const Snapshot& s, int desplazaCola, sf::Vector2f raton);
bool pantallaConfiguracion(sf::RenderWindow& w, const sf::Font& f, Config& cfg);  // false = el usuario cerró
bool pantallaEstadisticas(sf::RenderWindow& w, const sf::Font& f, const Estadisticas& e);  // true = nueva simulación, false = salir

#endif