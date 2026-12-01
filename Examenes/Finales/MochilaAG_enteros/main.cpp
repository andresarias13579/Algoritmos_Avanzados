#include <iostream>
#include <vector>
#include <map>
#include <cmath>
#include <algorithm>

#define ITERACIONES 10
#define NUMIND 20
#define TSELECCION 0.5
#define PCASAMIENTO 0.5
#define TMUTACION 0.3

using namespace std;

// [CAMBIO A ENTEROS]: La evaluación depende de qué representa cada número entero (1..k).
// Nota: Si tu problema busca MINIMIZAR un valor (ej. costo o carga), retorna (1.0 / valor)
// para que la ruleta siga premiando con mayor probabilidad a los mejores individuos.
double calculafitness(const vector<int> &cromo, int *datos, int k) {
    double fo = 0;
    // Lógica de evaluación según el valor entero de cromo[i] (entre 1 y k)
    for (int i = 0; i < cromo.size(); i++) {
        fo += cromo[i] * datos[i]; // Ejemplo genérico (reemplazar según el problema)
    }
    return fo;
}

// [CAMBIO A ENTEROS]: Verifica si el cromosoma entero incumple alguna restricción del problema
bool aberracion(const vector<int> &ind, int limite, int *datos, int k) {
    // Ejemplo: verificar que ningún gen esté fuera de rango [1, k] o que no exceda un límite
    for (int gen : ind) {
        if (gen < 1 || gen > k) return true;
    }
    return false; // Cambiar si existe una restricción de capacidad/validez
}

void muestrapoblacion(const vector<vector<int>> &poblacion, int *datos, int k) {
    for (int i = 0; i < poblacion.size(); i++) {
        for (int j = 0; j < poblacion[i].size(); j++) {
            cout << poblacion[i][j] << " ";
        }
        cout << " fo=" << calculafitness(poblacion[i], datos, k) << endl;
    }
}

// [CAMBIO A ENTEROS]: Se elimina decimal() porque pow(2, i) no sirve para enteros > 1.
// En su lugar, map<vector<int>, int> detecta cromosomas idénticos directamente.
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

// [CAMBIO A ENTEROS]: Genera genes aleatorios enteros entre 1 y k (en lugar de rand() % 2)
void generapoblacion(vector<vector<int>> &poblacion, int *datos, int n, int limite, int k) {
    int cont = 0;
    srand(1); // Usar semilla fija o time(NULL) si <ctime> está permitido
    while (cont < NUMIND) {
        vector<int> individuo;
        for (int i = 0; i < n; i++) {
            individuo.push_back(1 + rand() % k); // Valores enteros en [1, k]
        }
        if (!aberracion(individuo, limite, datos, k)) {
            poblacion.push_back(individuo);
            cont++;
        }
    }
}

// [CAMBIO A ENTEROS]: sumafitness ahora es double para soportar fitness decimales (ej. 1.0 / carga)
void calculasupervivencia(const vector<vector<int>> &poblacion,
                         vector<int> &supervivencia, int *datos, int k) {
    double sumafitness = 0;

    for (int i = 0; i < poblacion.size(); i++)
        sumafitness += calculafitness(poblacion[i], datos, k);

    for (int i = 0; i < poblacion.size(); i++) {
        int superfit = round(100.0 * calculafitness(poblacion[i], datos, k) / sumafitness);
        supervivencia.push_back(superfit);
    }
}

void cargaruleta(const vector<int> &supervivencia, int *ruleta) {
    int cont = 0;
    for (int i = 0; i < supervivencia.size(); i++) {
        for (int j = 0; j < supervivencia[i]; j++) {
            if (cont < 100) ruleta[cont++] = i; // Protección contra desbordamiento por redondeo
        }
    }
}

void seleccion(const vector<vector<int>> &poblacion, vector<vector<int>> &padres,
               int *datos, int k) {
    int ruleta[100];
    for (int i = 0; i < 100; i++) ruleta[i] = -1;

    vector<int> supervivencia;
    calculasupervivencia(poblacion, supervivencia, datos, k);
    cargaruleta(supervivencia, ruleta);
    int npadres = round(poblacion.size() * TSELECCION);

    for (int i = 0; i < npadres; i++) {
        int ticket = rand() % 100;
        if (ruleta[ticket] != -1)
            padres.push_back(poblacion[ruleta[ticket]]);
    }
}

// El cruce de un punto funciona igual para enteros y binarios
void creahijo(const vector<int> &padre, const vector<int> &madre, vector<int> &hijo) {
    int posi = round(padre.size() * PCASAMIENTO);

    for (int i = 0; i < posi; i++)
        hijo.push_back(padre[i]);
    for (int i = posi; i < madre.size(); i++)
        hijo.push_back(madre[i]);
}

void casamiento(vector<vector<int>> &poblacion, const vector<vector<int>> &padres,
                int *datos, int limite, int k) {
    for (int i = 0; i < padres.size(); i++) {
        for (int j = 0; j < padres.size(); j++) {
            if (i != j) {
                vector<int> hijo;
                creahijo(padres[i], padres[j], hijo);
                if (!aberracion(hijo, limite, datos, k))
                    poblacion.push_back(hijo);
            }
        }
    }
}

void regenerapoblacion(vector<vector<int>> &poblacion, int *datos, int k) {
    mataclon(poblacion);
    sort(poblacion.begin(), poblacion.end(),
         [datos, k](const vector<int> &a, const vector<int> &b) {
             return calculafitness(a, datos, k) > calculafitness(b, datos, k);
         });
    if (poblacion.size() > NUMIND)
        poblacion.erase(poblacion.begin() + NUMIND, poblacion.end());
}

// [CAMBIO A ENTEROS]: En lugar de negar bit (0<->1), cambia el gen por OTRO entero distinto en [1, k]
void mutacion(vector<vector<int>> &poblacion, vector<vector<int>> padres,
              int *datos, int limite, int k) {
    if (padres.empty() || k <= 1) return;
    int nmutaciones = round(padres[0].size() * TMUTACION);

    for (int i = 0; i < padres.size(); i++) {
        int cont = 0;
        while (cont < nmutaciones) {
            int gen = rand() % padres[i].size();
            int valorActual = padres[i][gen];
            int nuevoValor;
            do {
                nuevoValor = 1 + rand() % k;
            } while (nuevoValor == valorActual); // Garantiza que mute a un valor diferente

            padres[i][gen] = nuevoValor;
            cont++;
        }
        if (!aberracion(padres[i], limite, datos, k))
            poblacion.push_back(padres[i]);
    }
}

// [CAMBIO A ENTEROS]: Complemento entero en el rango [1, k] (1 pasa a k, 2 pasa a k-1, etc.)
void inversion(vector<vector<int>> &poblacion, vector<vector<int>> padres,
               int *datos, int limite, int k) {
    for (int i = 0; i < padres.size(); i++) {
        for (int j = 0; j < padres[i].size(); j++) {
            padres[i][j] = (k + 1) - padres[i][j];
        }
        if (!aberracion(padres[i], limite, datos, k))
            poblacion.push_back(padres[i]);
    }
}

void muestramejor(const vector<vector<int>> &poblacion, int *datos, int k) {
    int mejor = 0;
    for (int i = 0; i < poblacion.size(); i++) {
        if (calculafitness(poblacion[mejor], datos, k) < calculafitness(poblacion[i], datos, k))
            mejor = i;
    }

    cout << "\nLa mejor solucion tiene fitness = " << calculafitness(poblacion[mejor], datos, k) << endl;
    for (int i = 0; i < poblacion[mejor].size(); i++)
        cout << poblacion[mejor][i] << "  ";
    cout << endl;
}

void algoritmoGeneticoEnteros(int *datos, int n, int limite, int k) {
    vector<vector<int>> poblacion;
    generapoblacion(poblacion, datos, n, limite, k);

    for (int i = 0; i < ITERACIONES; i++) {
        vector<vector<int>> padres;
        seleccion(poblacion, padres, datos, k);
        casamiento(poblacion, padres, datos, limite, k);
        mataclon(poblacion);
        mutacion(poblacion, padres, datos, limite, k);
        // inversion(poblacion, padres, datos, limite, k); // Opcional según enunciado

        regenerapoblacion(poblacion, datos, k);
    }
    muestrapoblacion(poblacion, datos, k);
    muestramejor(poblacion, datos, k);
}

int main() {
    int datos[] = {15, 10, 8, 20, 5, 12, 18, 7};
    int n = sizeof(datos) / sizeof(datos[0]);
    int k = 4;      // Cantidad de valores enteros posibles (ej. 1, 2, 3, 4)
    int limite = 0; // Parámetro auxiliar si hay restricción

    algoritmoGeneticoEnteros(datos, n, limite, k);

    return 0;
}