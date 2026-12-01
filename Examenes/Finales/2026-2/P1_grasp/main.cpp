#include <cmath>
#include <iostream>
#include <string.h>
#include <vector>

using namespace std;
#include "Pedido.h"
#include "Camion.h"
#include "Ruta.h"

void imprimirSolucion(vector<Ruta> solucion) {

    int nroVehi = 1;
    int costoTotal = 0;
    for (int i=0; i<solucion.size(); i++) {
        cout<<"Camion "<<nroVehi<<": ";
        for (Pedido pedido : solucion[i].pedidos) {
            cout<<pedido.id<<"  ";
        }
        cout<<" - "<<solucion[i].peso<<" kg"<<endl;
        nroVehi++;
        costoTotal += solucion[i].costo;
    }
    cout<<"Costo total: "<<costoTotal<<"Soles"<<endl;
}

void quitarPedidosQueNoEntran(int capacidadDisponible,vector<Pedido> &pedidos,vector<Pedido> &pedidosNoSeleccionados) {

    vector<Pedido> seleccionados;
    for (Pedido pedido : pedidos) {
        if (capacidadDisponible >= pedido.peso) {
            seleccionados.push_back(pedido);
        }else pedidosNoSeleccionados.push_back(pedido);
    }
    pedidos = seleccionados;
}

bool camionLleno(Camion camion,vector<Pedido> pedidos) {
    for (Pedido pedido : pedidos) {
        if (pedido.peso <= camion.capacidad) return false;
    }
    return true;
}

void cambiarCamion(Camion &camion,vector<Camion> camiones, vector<bool> &camionesLlenos) {
    //marca el camion actual como lleno
    camionesLlenos[camion.id-1] = true;
    for (Camion camioncito : camiones) {
        if (camionesLlenos[camioncito.id-1] == false) camion = camioncito;
    }
}

void hallarBetaYTau(double &beta,double &tau,vector<Pedido> pedidos,vector<vector<int>>costoEntrega,Camion camion) {
    int camionActual = camion.id-1;
    int menor=9999,mayor=0;
    for (Pedido pedido : pedidos) {
        int costo = costoEntrega[camionActual][pedido.zona-1];
        if (costo < menor) menor = costo;
        if (costo > mayor) mayor = costo;
    }
    beta = menor;
    tau = mayor;
}

vector<Pedido> armarRCL(pedidos,camion,costoEntrega,umbral,pedidosNoSeleccionados) {

}

vector<Ruta> construirSolucion(vector<Camion>camiones,vector<vector<int>>costoEntrega,
    vector<Pedido>pedidos,double alpha) {
    vector<Pedido> pedidosSolu;
    vector<Pedido> pedidosNoSeleccionados;
    vector<bool> camionesLlenos(camiones.size(),false);
    Camion camion = camiones[0];
    while (true) {
        quitarPedidosQueNoEntran(camion.capacidad,pedidos,pedidosNoSeleccionados);
        if (pedidos.empty() and pedidosNoSeleccionados.empty()) break;
        if (camionLleno(camion,pedidos)) cambiarCamion(camion,camiones,camionesLlenos);
        double beta,tau;
        hallarBetaYTau(beta,tau,pedidos,costoEntrega,camion);
        double umbral = beta + alpha*(beta-tau);
        vector<Pedido> RCL = armarRCL(pedidos,camion,costoEntrega,umbral,pedidosNoSeleccionados);
        Pedido pedidoSeleccionado = pedidos[rand()%RCL.size()];
        quitarPedidoSeleccionado(pedidoSeleccionado,pedidoSeleccionado,pedidosNoSeleccionados);
        pedidosSolu.push_back(pedidoSeleccionado);
        camion.capacidad -= pedidoSeleccionado.peso;
        pedidos = pedidosNoSeleccionados;
    }

    vector<Ruta> solucion;
    solucion.
    return solucion;
}

vector<Ruta> grasp(vector<Camion> camiones,vector<vector<int>>costoEntrega,vector<Pedido> pedidos,
    int iteraciones,double alpha) {
    vector<Ruta> mejorSolucion;
    for (int i=0; i<iteraciones; i++) {
        vector<Ruta> solucion;
        solucion = construirSolucion(camiones,costoEntrega,pedidos,alpha);
        solucion = mejorarSolucion();
        if (esUnaMejorSolucion(mejorSolucion,solucion)) mejorSolucion = solucion;
    }
    return mejorSolucion;
}

int main() {
    vector<Pedido> pedidos{
        {'A',15,1},
        {'B',10,2},
        {'C',20,1},
        {'D',12,2},
        {'E',8,1},
        {'F',18,2}
    };
    vector<vector<int>> costoEntrega{
        {4,9},
        {7,3},
        {5,6}
    };
    vector<Camion> camiones{
        {1,40},
        {2,35},
        {3,50}
    };
    int iteraciones = 1000;
    double alpha = 0.2;

    vector<Ruta> solucion = grasp(camiones,costoEntrega,pedidos,iteraciones,alpha);

    imprimirSolucion(solucion);

    return 0;
}