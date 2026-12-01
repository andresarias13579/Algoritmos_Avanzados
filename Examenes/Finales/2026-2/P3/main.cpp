#include <iostream>
#include <vector>
#include <map>
#include <cmath>
#include <algorithm>
#include <iomanip>

#define NUMIND 10
#define TSELECCION 0.5
#define PCASAMIENTO 0.4
#define TMUTACION 0.3

using namespace std;

// Estrategia: Calcula la carga acumulada de cada servidor sumando los tiempos de las tareas
// asignadas a él según el cromosoma, y retorna la carga máxima (makespan) encontrada.
int calcularCargaMaxima(const vector<int> &cromo, const vector<int> &tiempos, int numServidores, vector<int> &cargas) {
    cargas.assign(numServidores, 0);
    for (int i = 0; i < cromo.size(); i++) {
        int servidor = cromo[i] - 1; // Convertimos índice 1..M a 0..M-1
        cargas[servidor] += tiempos[i];
    }
    int maxCarga = 0;
    for (int c : cargas) {
        if (c > maxCarga) maxCarga = c;
    }
    return maxCarga;
}

// Estrategia: Evalúa la calidad de un individuo invirtiendo la carga máxima (100.0 / cargaMaxima).
// Como el objetivo es minimizar la carga máxima y la ruleta favorece valores altos, a menor
// carga máxima se obtiene un mayor valor de fitness.
double calculafitness(const vector<int> &cromo, const vector<int> &tiempos, int numServidores) {
    vector<int> cargas;
    int maxCarga = calcularCargaMaxima(cromo, tiempos, numServidores, cargas);
    if (maxCarga == 0) return 0;
    return 100.0 / maxCarga;
}

// Estrategia: Valida que el cromosoma sea una solución factible verificando que cada tarea
// esté asignada a un servidor válido dentro del rango entero [1, numServidores].
bool aberracion(const vector<int> &ind, int numServidores) {
    for (int gen : ind) {
        if (gen < 1 || gen > numServidores) return true;
    }
    return false;
}

// Estrategia: Elimina individuos duplicados (clones) de la población utilizando un mapa
// indexado directamente por el vector cromosómico para conservar solo soluciones únicas.
void mataclon(vector<vector<int>> &poblacion) {
    map<vector<int>, int> indunicos;
    for (int i = 0; i < poblacion.size(); i++) {
        indunicos[poblacion[i]] = 1;
    }
    poblacion.clear();
    for (auto it = indunicos.begin(); it != indunicos.end(); it++) {
        poblacion.push_back(it->first);
    }
}

// Estrategia: Genera la población inicial de NUMIND individuos de forma aleatoria,
// asignando a cada gen (tarea) un servidor entero aleatorio en el rango [1, numServidores].
void generapoblacion(vector<vector<int>> &poblacion, int nTareas, int numServidores) {
    int cont = 0;
    while (cont < NUMIND) {
        vector<int> individuo;
        for (int i = 0; i < nTareas; i++) {
            individuo.push_back(1 + rand() % numServidores);
        }
        if (!aberracion(individuo, numServidores)) {
            poblacion.push_back(individuo);
            cont++;
        }
    }
}

// Estrategia: Calcula el porcentaje de supervivencia proporcional de cada individuo respecto
// a la suma total de fitness de la población para construir la ruleta probabilística.
void calculasupervivencia(const vector<vector<int>> &poblacion, vector<int> &supervivencia,
                         const vector<int> &tiempos, int numServidores) {
    double sumafitness = 0;
    for (int i = 0; i < poblacion.size(); i++)
        sumafitness += calculafitness(poblacion[i], tiempos, numServidores);

    for (int i = 0; i < poblacion.size(); i++) {
        int superfit = round(100.0 * calculafitness(poblacion[i], tiempos, numServidores) / sumafitness);
        supervivencia.push_back(superfit);
    }
}

// Estrategia: Llena el arreglo de la ruleta asignando a cada individuo una cantidad de espacios
// proporcional a su porcentaje de supervivencia.
void cargaruleta(const vector<int> &supervivencia, int *ruleta) {
    int cont = 0;
    for (int i = 0; i < supervivencia.size(); i++) {
        for (int j = 0; j < supervivencia[i]; j++) {
            if (cont < 100) ruleta[cont++] = i;
        }
    }
}

// Estrategia: Aplica selección natural probabilística mediante el método de la ruleta para
// escoger al conjunto de padres según la tasa de selección TSELECCION (50%).
void seleccion(const vector<vector<int>> &poblacion, vector<vector<int>> &padres,
               const vector<int> &tiempos, int numServidores) {
    int ruleta[100];
    for (int i = 0; i < 100; i++) ruleta[i] = -1;

    vector<int> supervivencia;
    calculasupervivencia(poblacion, supervivencia, tiempos, numServidores);
    cargaruleta(supervivencia, ruleta);

    int npadres = round(poblacion.size() * TSELECCION);
    for (int i = 0; i < npadres; i++) {
        int ticket = rand() % 100;
        if (ruleta[ticket] != -1)
            padres.push_back(poblacion[ruleta[ticket]]);
    }
}

// Estrategia: Operador de cruce de un punto que combina la primera porción de genes del padre
// (determinada por PCASAMIENTO = 40%) con la porción restante de la madre.
void creahijo(const vector<int> &padre, const vector<int> &madre, vector<int> &hijo) {
    int posi = round(padre.size() * PCASAMIENTO);
    for (int i = 0; i < posi; i++)
        hijo.push_back(padre[i]);
    for (int i = posi; i < madre.size(); i++)
        hijo.push_back(madre[i]);
}

// Estrategia: Recombina pares de padres seleccionados para generar nuevos descendientes
// y los incorpora a la población si son soluciones válidas.
void casamiento(vector<vector<int>> &poblacion, const vector<vector<int>> &padres, int numServidores) {
    for (int i = 0; i < padres.size(); i++) {
        for (int j = 0; j < padres.size(); j++) {
            if (i != j) {
                vector<int> hijo;
                creahijo(padres[i], padres[j], hijo);
                if (!aberracion(hijo, numServidores))
                    poblacion.push_back(hijo);
            }
        }
    }
}

// Estrategia: Elimina clones, ordena la población de mayor a menor fitness (menor carga máxima)
// y conserva únicamente los NUMIND mejores individuos para la siguiente generación.
void regenerapoblacion(vector<vector<int>> &poblacion, const vector<int> &tiempos, int numServidores) {
    mataclon(poblacion);
    sort(poblacion.begin(), poblacion.end(),
         [&tiempos, numServidores](const vector<int> &a, const vector<int> &b) {
             return calculafitness(a, tiempos, numServidores) > calculafitness(b, tiempos, numServidores);
         });
    if (poblacion.size() > NUMIND)
        poblacion.erase(poblacion.begin() + NUMIND, poblacion.end());
}

// Estrategia: Aplica mutación entera alterando genes aleatorios (según TMUTACION = 30%) y
// reemplazando el servidor asignado por otro servidor distinto válido en [1, numServidores].
void mutacion(vector<vector<int>> &poblacion, vector<vector<int>> padres, int numServidores) {
    if (padres.empty() || numServidores <= 1) return;
    int nmutaciones = round(padres[0].size() * TMUTACION);

    for (int i = 0; i < padres.size(); i++) {
        int cont = 0;
        while (cont < nmutaciones) {
            int gen = rand() % padres[i].size();
            int actual = padres[i][gen];
            int nuevo;
            do {
                nuevo = 1 + rand() % numServidores;
            } while (nuevo == actual);
            padres[i][gen] = nuevo;
            cont++;
        }
        if (!aberracion(padres[i], numServidores))
            poblacion.push_back(padres[i]);
    }
}

// Estrategia: Muestra la mejor asignación encontrada en la población final, detallando el
// servidor asignado a cada tarea, la carga total por servidor y la carga máxima alcanzada.
void muestramejor(const vector<vector<int>> &poblacion, const vector<int> &tiempos,
                  int numServidores, int iteraciones) {
    int mejor = 0;
    for (int i = 0; i < poblacion.size(); i++) {
        if (calculafitness(poblacion[mejor], tiempos, numServidores) <
            calculafitness(poblacion[i], tiempos, numServidores)) {
            mejor = i;
        }
    }

    vector<int> cargas;
    int cargaMax = calcularCargaMaxima(poblacion[mejor], tiempos, numServidores, cargas);

    cout << "==========================================================" << endl;
    cout << "RESULTADO CON " << iteraciones << " ITERACIONES:" << endl;
    cout << "Asignacion de tareas a servidores: [";
    for (int i = 0; i < poblacion[mejor].size(); i++) {
        cout << poblacion[mejor][i] << (i < poblacion[mejor].size() - 1 ? ", " : "");
    }
    cout << "]" << endl;

    cout << "\nDetalle por tarea:" << endl;
    for (int i = 0; i < poblacion[mejor].size(); i++) {
        cout << "  Tarea " << (i + 1) << " (tiempo " << setw(2) << tiempos[i]
             << ") -> Servidor " << poblacion[mejor][i] << endl;
    }

    cout << "\nCargas obtenidas por servidor:" << endl;
    for (int s = 0; s < numServidores; s++) {
        cout << "  Servidor " << (s + 1) << ": " << cargas[s] << endl;
    }
    cout << "Carga maxima alcanzada: " << cargaMax << endl;
    cout << "==========================================================\n" << endl;
}

// Estrategia: Controla el flujo evolutivo del algoritmo genético entero durante la cantidad
// de generaciones indicada (selección, cruce, control de clones, mutación y elitismo).
void balanceoServidoresAG(const vector<int> &tiempos, int numServidores, int iteraciones, int semilla) {
    srand(semilla);
    vector<vector<int>> poblacion;
    generapoblacion(poblacion, tiempos.size(), numServidores);

    for (int i = 0; i < iteraciones; i++) {
        vector<vector<int>> padres;
        seleccion(poblacion, padres, tiempos, numServidores);
        casamiento(poblacion, padres, numServidores);
        mataclon(poblacion);
        mutacion(poblacion, padres, numServidores);
        regenerapoblacion(poblacion, tiempos, numServidores);
    }

    muestramejor(poblacion, tiempos, numServidores, iteraciones);
}

int main() {
    vector<int> tiempos = {15, 10, 8, 20, 5, 12, 18, 7};
    int numServidores = 4;

    // Primera prueba: 10 iteraciones
    balanceoServidoresAG(tiempos, numServidores, 10, 42);

    // Segunda prueba: 50 iteraciones
    balanceoServidoresAG(tiempos, numServidores, 50, 42);

    return 0;
}