#include <iostream>
#include <vector>
#include <map>
#include <ctime>
#include <cmath>
#include <algorithm>
#include <iomanip>


#define ITERACIONES 100
#define NUMIND 15
#define TSELECCION 0.5
#define PCASAMIENTO 0.5
#define TMUTACION 0.1

using namespace  std;
#include "Caracteristica.h"
#include "Redundantes.h"



int buscaIndice(const vector<Caracteristica> &car, const string &id) {
    for (int i = 0; i < car.size(); i++)
        if (car[i].id == id) return i;
    return -1;
}

double pesoNeto(const vector<int> &cromo, const vector<Caracteristica> &car,
                const vector<Redundante> &red) {
    vector<double> factor(car.size(), 1.0);
    vector<bool> reducida(car.size(), false);
    for (const Redundante &r : red) {
        int a = buscaIndice(car, r.i), b = buscaIndice(car, r.j);
        if (cromo[a] == 1 && cromo[b] == 1) {
            if (!reducida[a]) {
                factor[a] = 1 - r.reduccion;
                reducida[a] = true;
            }
            if (!reducida[b]) {
                factor[b] = 1 - r.reduccion;
                reducida[b] = true;
            }
        }
    }
    double suma = 0;
    for (int i = 0; i < cromo.size(); i++)
        if (cromo[i] == 1) suma += car[i].peso * factor[i];
    return suma;
}

double calculafitness(const vector<int> &cromo, const vector<Caracteristica> &car,
                      const vector<Redundante> &red) {
    int c = 0;
    for (int g : cromo) c += g;
    if (c == 0) return 0;
    return pesoNeto(cromo, car, red) / c;   // peso neto entre cantidad de características
}

bool aberracion(vector<int>ind) {
    for (int i:ind) {
        if (i==1) return false;
    }

    return true;
}

void muestrapoblacion(vector<vector<int>>poblacion,vector<Caracteristica> caracteristicas) {
    for(int i=0;i<poblacion.size();i++) {
        for(int j=0;j<poblacion[i].size();j++) {
            cout<<poblacion[i][j]<<" ";
        }
        // cout<<" fo="<< calculafitness(poblacion[i],paq)<<endl;
    }

}

int decimal(vector<int>ind) {
    int num=0;
    for (int i=0;i<ind.size();i++)
        num+=ind[i]*pow(2,i);
    return num;
}

void mataclon(vector<vector<int>> &poblacion) {
    map<int,vector<int>> indunicos;

    for(int i=0;i<poblacion.size();i++) {
        int dec=decimal(poblacion[i]);
        indunicos[dec]=poblacion[i];
    }
    poblacion.clear();
    for(map<int,vector<int>>::iterator it=indunicos.begin();
        it!=indunicos.end();it++) {
        poblacion.push_back(it->second);
    }
}


void generapoblacion(vector<vector<int>> &poblacion,vector<Caracteristica> caracteristicas,int n) {
    int cont=0;
    srand(time(NULL));
    while (cont<NUMIND) {
        vector<int> individuo;
        // aqui también cambiar
        for (int i=0; i<n; i++)
            individuo.push_back(rand()%2);
        if (!aberracion(individuo)) {
            poblacion.push_back(individuo);
            cont++;
        }
    }
}

void calculasupervivencia(vector<vector<int>>poblacion,
    vector<int> &supervivencia,vector<Caracteristica> caracteristicas,int n,vector<Redundante> redundantes) {
    int sumafitness=0;

    for(int i=0;i<poblacion.size();i++)
        sumafitness+=calculafitness(poblacion[i],caracteristicas,redundantes);
    for (int i=0;i<poblacion.size();i++) {
        int superfit;
        superfit=round(100*(double)calculafitness(poblacion[i],caracteristicas,redundantes)/sumafitness);
        supervivencia.push_back(superfit);
    }
}
void cargaruleta(vector<int >supervivencia,int *ruleta) {
    int cont=0;
    for (int i=0;i<supervivencia.size();i++)
        for (int j=0;j<supervivencia[i];j++) {
            ruleta[cont++]=i;
        }
}



void seleccion(vector<vector<int>>poblacion,vector<vector<int>> &padres,vector<Caracteristica> caracteristicas,
    int n,vector<Redundante> redundantes) {
    int ruleta[100]{-1};
    vector<int>supervivencia;
    calculasupervivencia(poblacion,supervivencia,caracteristicas,n,redundantes);
    cargaruleta(supervivencia,ruleta);
    int npadres=round(poblacion.size()*TSELECCION);

    for (int i=0;i<npadres;i++) {
        int ticket=rand()%100;
        if (ruleta[ticket]!=-1)
            padres.push_back(poblacion[ruleta[ticket]]);
    }
    //muestrapoblacion(padres,paq);
}

void creahijo(vector<int>padre,vector<int>madre,
    vector<int>&hijo) {
    int posi=round(padre.size()*PCASAMIENTO);

    for (int i=0;i<posi;i++)
        hijo.push_back(padre[i]);
    for (int i=posi;i<madre.size();i++)
        hijo.push_back(madre[i]);
}

void casamiento(vector<vector<int>> &poblacion,vector<vector<int>>padres,
    vector<Caracteristica> caracteristicas,vector<Redundante> redundantes) {

    for(int i=0;i<padres.size();i++)
        for(int j=0;j<padres.size();j++) {
            if (i!=j) {
                vector<int>hijo;
                creahijo(padres[i],padres[j],hijo);
                if (!aberracion(hijo))
                    poblacion.push_back(hijo);
            }


        }
}


void regenerapoblacion(vector<vector<int>> &poblacion,
        vector<Caracteristica>caracteristicas,vector<Redundante> redundantes) {
    mataclon(poblacion);
    // se evita emplear variables globales
    sort(poblacion.begin(), poblacion.end(),
         [caracteristicas,redundantes](const vector<int>& a, const vector<int>& b) {
            double suma=0, sumb=0;
            for(int i=0;i<a.size();i++)
                suma += calculafitness(a, caracteristicas,redundantes);
            for(int i=0;i<b.size();i++)
                sumb += calculafitness(b, caracteristicas,redundantes);

            return suma > sumb;
         });
    if (poblacion.size()>NUMIND)
        poblacion.erase(poblacion.begin()+NUMIND,poblacion.end());

}

void mutacion(vector<vector<int>> &poblacion,vector<vector<int>>padres,
    vector<Caracteristica> caracteristicas,vector<Redundante>redundantes) {
    int nmutaciones=round(padres[0].size()*TMUTACION);
    for (int i=0;i<padres.size();i++) {
        int cont=0;
        while (cont<nmutaciones) {
            int gen=rand()%padres[i].size();
            //aqui hay que cambiar si son numeros enteros
            if (padres[i][gen]==0) padres[i][gen]=1;
            else padres[i][gen]=0;
            cont++;
        }
        if (!aberracion(padres[i]))
            poblacion.push_back(padres[i]);
    }
}

void inversion(vector<vector<int>> &poblacion,vector<vector<int>>padres,
    int *paq, int peso) {

    for (int i=0;i<padres.size();i++) {
        for (int j=0;j<padres[i].size();j++) {
            //cambiar para numeros enteros
            if (padres[i][j]==0) padres[i][j]=1;
            else padres[i][j]=0;
        }
        if (!aberracion(padres[i]))
            poblacion.push_back(padres[i]);
    }
}
void muestraMejoresOpciones(const vector<vector<int>> &poblacion,
                            const vector<Caracteristica> &caracteristicas,
                            const vector<Redundante> &redundantes) {
    cout << "\n--- LISTA DE MEJORES OPCIONES (POBLACION FINAL) ---" << endl;
    cout << left << setw(35) << "Cromosoma / Caracteristicas"
         << setw(15) << "Peso neto"
         << setw(15) << "Cant. caract."
         << setw(15) << "Fitness" << endl;
    cout << string(75, '-') << endl;

    for (int i = 0; i < poblacion.size(); i++) {
        string listaCar = "";
        int cant = 0;

        // Identificar qué características están activas (gen == 1)
        for (int j = 0; j < poblacion[i].size(); j++) {
            if (poblacion[i][j] == 1) {
                if (!listaCar.empty()) listaCar += ", ";
                listaCar += caracteristicas[j].id;
                cant++;
            }
        }

        double pNeto = pesoNeto(poblacion[i], caracteristicas, redundantes);
        double fit = calculafitness(poblacion[i], caracteristicas, redundantes);

        string etiqueta = "I" + to_string(i + 1) + " -> " + listaCar;
        if (i == 0) etiqueta += " (mejor)";

        cout << left << setw(35) << etiqueta
             << setw(15) << fixed << setprecision(2) << pNeto
             << setw(15) << cant
             << setw(15) << fixed << setprecision(4) << fit << endl;
    }

    // Mostrar explícitamente la mejor lista de características (posición 0)
    if (!poblacion.empty()) {
        cout << "\nLuego, la lista mas corta de caracteristicas que mejor diagnostican diabetes es I1: ";
        bool primero = true;
        for (int j = 0; j < poblacion[0].size(); j++) {
            if (poblacion[0][j] == 1) {
                if (!primero) cout << ", ";
                cout << caracteristicas[j].id << " (" << caracteristicas[j].descripcion << ")";
                primero = false;
            }
        }
        cout << endl;
    }
}
// int muestramejor(vector<vector<int>> poblacion,vector<Caracteristica> caracteristicas,
//     vector<Redundante>redundantes){
//     int mejor=0;
//     // puede mejorarse ya que esta muestra mejor lo busca en toda la poblaciÃ³n
//     // desde luego se puede asumir que es la posiciÃ³n 0 para nuestro caso
//     for(int i=0;i<poblacion.size();i++)
//         if(calculafitness(poblacion[mejor],caracteristicas,redundantes) <
//             calculafitness(poblacion[i],caracteristicas,redundantes))
//             mejor=i;
//
//     cout << endl<<"La mejor solucion es:" << calculafitness(poblacion[mejor],paq)<<endl;
//     for(int i=0;i<poblacion[mejor].size();i++)
//         cout << poblacion[mejor][i] << "  ";
//
//     cout << endl;
//     return peso-calculafitness(poblacion[mejor],paq);
// }

void mochilaAG(vector<Caracteristica> caracteristicas,int n,vector<Redundante> redundantes) {
    vector<vector<int>> poblacion;
    generapoblacion(poblacion,caracteristicas,n);

    for(int i=0;i<ITERACIONES;i++) {
        vector<vector<int>>padres;
        muestrapoblacion(poblacion,caracteristicas);
        cout << endl;
        seleccion(poblacion,padres,caracteristicas,n,redundantes);
        casamiento(poblacion,padres,caracteristicas,redundantes);
        mataclon(poblacion);
        mutacion((poblacion),padres,caracteristicas,redundantes);
        // inversion(poblacion,padres,paq,peso);

        regenerapoblacion(poblacion,caracteristicas,redundantes);
        muestrapoblacion(poblacion,caracteristicas);
        // muestramejor(poblacion,caracteristicas,redundantes);

    }
    muestraMejoresOpciones(poblacion,caracteristicas,redundantes);

}

int main() {

    vector<Caracteristica> caracteristicas{
        {"F1",0.85 ,"Edad del paciente"},
        {"F2",0.72 ,"Índice de masa corporal"},
        {"F3",0.91 ,"Nivel de glucosa"},
        {"F4",0.60 ,"Presión sistólica"},
        {"F5",0.78 ,"Colesterol total"},
        {"F6",0.45 ,"Horas de ejercicio"},
        {"F7",0.88 ,"Antecedentes familiares"},
        {"F8",0.55 ,"Horas de sueño"}
    };

    vector<Redundante> redundantes{
        {"F1","F3",0.3},
        {"F1","F7",0.25},
        {"F3","F7",0.2},
        {"F2","F5",0.35},
        {"F4","F8",0.15},
    };
    int n=caracteristicas.size();

    mochilaAG(caracteristicas,n,redundantes);

    return 0;
}