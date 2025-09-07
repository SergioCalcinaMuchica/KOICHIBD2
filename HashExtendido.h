#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <bitset>
#include <functional>
#include <unordered_set>

using namespace std;

using LBA = int;

struct Bucket{
    int localDepth;
    int capacidadMax;
    vector<pair<string, LBA>> entradas;

    Bucket(int depth, int capacidad=3){
        localDepth = depth;
        capacidadMax = capacidad;
    }

    bool estaLleno(){
        if(entradas.size()>= capacidadMax){
            return true;
        }
        return false;
    }

    void insertar(const string& clave, LBA lba) {
        entradas.emplace_back(clave, lba);
    }

    vector<LBA> buscar(const string& clave){
        vector<LBA> resultados;
        for(const auto& par: entradas){
            if(par.first==clave){
                resultados.push_back(par.second);
            }
        }
        return resultados;
    }
};

class HashExtendido{
    public:
    int globalDepth;
    vector<Bucket*> directorio;

    size_t funcionHash(const string& clave); //m->binario
    string obtenerPostfijo(size_t valorHash, int bits); //prefijo n bits
    void dividirBucket(int indice); // divide el bucket en dos y actualiza el directorio si es necesario

    HashExtendido();
    ~HashExtendido();
    void insertar(const string& clave, LBA lba);
    vector<LBA> buscar(const string& clave);
    void imprimirEstado();
};