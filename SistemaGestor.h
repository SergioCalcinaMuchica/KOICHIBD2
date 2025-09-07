#pragma once
#include <vector>
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <memory>
#include "BufferManager.h"
//#include "HashExtendido.h"
#include "pru.h"
#include "Btree.h"

using namespace std;
struct Atributo {
    string nombre;
    string tipo; // Ej: "INT", "STRING", "FLOAT"
    int longitud;
};
struct Condicion {
    string campo;
    string operador;
    string valor;
};
template<typename T>
bool compare(T a, T b, const string& op) {
    if (op == "=") return a == b;
    if (op == "!=") return a != b;
    if (op == "<") return a < b;
    if (op == "<=") return a <= b;
    if (op == ">") return a > b;
    if (op == ">=") return a >= b;
    return false;
}
class SistemaGestor {
public:
    BufferManager* buffer;
    int tamSector; //para las restricciones maybe 
    int sectoresPorBloque; //para las restricciones maybe
    unordered_map<string, unique_ptr<ExtendibleHash>> indices;
    SistemaGestor(BufferManager* b); // constructor

    // Funciones de administración
    bool obtenerDatosEsquema(const string& nombreEsquema,vector<string>& atributos,vector<string>& tipos,vector<int>& bytesMax,int& tamRegistroTotal,int& LBAesquema,int& indiceBaseRegistros);
    vector<string> parseCSVLine(string& linea);
    int BloqueNDisponible();
    bool verificarEsquemaExiste(string nombreEsquema, int* LBAesquema);
    void insertarEsquema();
    //int cargarEsquema(string nombreEsquema); // Busca el esquema y va a la direccion del bloque donde empieza dicho esquema, devuelve el LBA
    void insertarNRegistro(int n);
    void eliminarRegistro(int n, string nameEsquema);
    void seleccionarRegistros(string nombreEsquema); // SELECT *
    void seleccionarWhere(string nombreEsquema, const vector<Condicion>& condiciones);
    void reconstruirTodosLosIndices(); 
    void decrementarStockPorISBN(const string& isbn, const string& nameEsquema, const string& nombreCampoStock);
    void modificarValorPorISBN(const string& isbn, const string& nameEsquema, const string& campoAModificar, const string& nuevoValorStr);
    void imprimirNombresIndicesHash();
};
