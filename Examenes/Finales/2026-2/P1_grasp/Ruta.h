//
// Created by Andres on 28/11/2026.
//

#ifndef P1_GRASP_RUTA_H
#define P1_GRASP_RUTA_H
#include <vector>

struct Ruta {
    vector<Pedido> pedidos;
    int camion;
    int costo;
    int peso;
};

#endif //P1_GRASP_RUTA_H
