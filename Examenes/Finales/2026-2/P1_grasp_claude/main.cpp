#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <climits>
#include <cstdlib>
#include <ctime>
using namespace std;

struct Pedido { char id; int peso; int zona; };
struct Camion { int id; int capacidad; };
struct Candidato { int p; int j; int costo; };   // par (pedido, camion) factible
struct Solucion {
    vector<vector<int>> pedidosPorCamion;         // indices de pedidos por camion
    vector<int> carga;                            // kg usados por camion
    int costoTotal;
    bool valida;
};

/* Estrategia: GRASP fase de construccion con una sola RCL sobre pares (pedido, camion)
   factibles. Criterio voraz: minimizar costoEntrega[camion][zona]. Se calcula beta (mejor)
   y tau (peor) y RCL = { x : c(x) <= beta + alfa*(tau - beta) }. Se elige uno al azar. */
Solucion construirGRASP(const vector<Pedido> &pedidos, const vector<Camion> &camiones,
                        const vector<vector<int>> &costoEntrega, double alfa) {
    int np = pedidos.size(), nc = camiones.size();
    Solucion s;
    s.pedidosPorCamion.assign(nc, vector<int>());
    s.carga.assign(nc, 0);
    s.costoTotal = 0;
    s.valida = true;
    vector<bool> asignado(np, false);

    for (int k = 0; k < np; k++) {
        // N: pares (pedido pendiente, camion) donde el pedido cabe
        vector<Candidato> N;
        for (int p = 0; p < np; p++) {
            if (asignado[p]) continue;
            for (int j = 0; j < nc; j++) {
                if (s.carga[j] + pedidos[p].peso <= camiones[j].capacidad) {
                    Candidato c;
                    c.p = p; c.j = j;
                    c.costo = costoEntrega[j][pedidos[p].zona - 1];
                    N.push_back(c);
                }
            }
        }
        if (N.empty()) { s.valida = false; return s; }   // un pedido no cabe en ningun camion

        // beta (mejor = menor costo) y tau (peor = mayor costo)
        int beta = INT_MAX, tau = INT_MIN;
        for (const Candidato &c : N) {
            if (c.costo < beta) beta = c.costo;
            if (c.costo > tau) tau = c.costo;
        }

        // RCL
        double umbral = beta + alfa * (tau - beta);
        vector<Candidato> RCL;
        for (const Candidato &c : N)
            if (c.costo <= umbral) RCL.push_back(c);

        // seleccion aleatoria dentro de la RCL
        Candidato elegido = RCL[rand() % RCL.size()];
        s.pedidosPorCamion[elegido.j].push_back(elegido.p);
        s.carga[elegido.j] += pedidos[elegido.p].peso;
        s.costoTotal += elegido.costo;
        asignado[elegido.p] = true;
    }
    return s;
}

/* Estrategia: imprime la mejor solucion GRASP encontrada */
void imprimirSolucion(const Solucion &s, const vector<Pedido> &pedidos,
                      const vector<Camion> &camiones) {
    for (int j = 0; j < (int)camiones.size(); j++) {
        cout << "Camion " << camiones[j].id << ": ";
        for (int i = 0; i < (int)s.pedidosPorCamion[j].size(); i++) {
            if (i > 0) cout << ", ";
            cout << pedidos[s.pedidosPorCamion[j][i]].id;
        }
        cout << " - " << s.carga[j] << "/" << camiones[j].capacidad << " kg" << endl;
    }
    cout << "Costo total: " << s.costoTotal << " soles" << endl;
}

/* Estrategia: GRASP, se repite la construccion 1000 veces y se conserva la mejor */
int main() {
    srand(time(NULL));
    vector<Camion> camiones = {
        {1, 40},
        {2, 35},
        {3, 50}
    };
    vector<Pedido> pedidos = {
        {'A', 15, 1},
        {'B', 10, 2},
        {'C', 20, 1},
        {'D', 12, 2},
        {'E', 8, 1},
        {'F', 18, 2}
    };
    vector<vector<int>> costoEntrega = {
        {4, 9},
        {7, 3},
        {5, 6}
    };   // [camion][zona]
    double alfa = 0.20;

    Solucion mejor;
    mejor.valida = false;
    mejor.costoTotal = INT_MAX;
    for (int it = 0; it < 1000; it++) {
        Solucion s = construirGRASP(pedidos, camiones, costoEntrega, alfa);
        if (s.valida && s.costoTotal < mejor.costoTotal) mejor = s;
    }
    if (mejor.valida) imprimirSolucion(mejor, pedidos, camiones);
    else cout << "No se encontro solucion valida" << endl;
    return 0;
}
