#include <iostream>
#include <vector>
#include <bitset>
#include <cmath>
#include <map>
#include <optional>
#include <string>    // Necesario para std::string
#include <utility>   // Necesario para std::pair
#include <functional>// Necesario para std::hash

using namespace std;

// CAMBIO: 'valor' ahora es un par para guardar {LBA, offset}
// CAMBIO: 'clave' ahora es un string
struct Par {
    string clave;
    pair<int, int> valor; 
    Par(const string& c, pair<int, int> v) : clave(c), valor(v) {}
};

struct Bucket {
    int localDepth;
    vector<Par> datos;

    Bucket(int depth) : localDepth(depth) {}

    bool isFull(int maxSize) const {
        return datos.size() >= maxSize;
    }

    // CAMBIO: Acepta string como clave y pair<int, int> como valor
    void insert(const string& clave, pair<int, int> valor) {
        // Si ya existe, actualizar
        for (auto& par : datos) {
            if (par.clave == clave) {
                par.valor = valor;
                return;
            }
        }
        datos.emplace_back(clave, valor);
    }

    // CAMBIO: Busca por string y devuelve un optional<pair<int, int>>
    optional<pair<int, int>> find(const string& clave) const {
        for (const auto& par : datos) {
            if (par.clave == clave)
                return par.valor;
        }
        return nullopt;
    }

    void print() const {
        for (const auto& par : datos)
            cout << "(\"" << par.clave << "\", {" << par.valor.first << "," << par.valor.second << "}) ";
    }

    void remove(const string& clave) {
        for (auto it = datos.begin(); it != datos.end(); ++it) {
            // Si encontramos un 'Par' con la clave que queremos borrar...
            if (it->clave == clave) {
                // ...lo eliminamos del vector y salimos de la función.
                datos.erase(it);
                return; 
            }
        }
    }

};

class ExtendibleHash {
private:
    int globalDepth;
    int bucketSize;
    vector<Bucket*> directory;

    // CAMBIO: La función hash ahora procesa un string
    int hash(const string& key) const {
        // Usa el hash estándar de C++ para strings y luego aplica la máscara
        return std::hash<string>{}(key) & ((1 << globalDepth) - 1);
    }

    string bin(int value, int bits) const {
        return bitset<32>(value).to_string().substr(32 - bits);
    }

    void doubleDirectory() {
        int oldSize = directory.size();
        directory.resize(oldSize * 2);
        for (int i = 0; i < oldSize; ++i)
            directory[i + oldSize] = directory[i];
        globalDepth++;
    }

    void splitBucket(int index) {
        Bucket* oldBucket = directory[index];
        int oldLocalDepth = oldBucket->localDepth;
        Bucket* newBucket = new Bucket(oldLocalDepth + 1);
        oldBucket->localDepth++;

        vector<Par> temp = oldBucket->datos;
        oldBucket->datos.clear();

        int mask = 1 << oldLocalDepth;
        for (int i = 0; i < directory.size(); ++i) {
            if (directory[i] == oldBucket && (i & mask))
                directory[i] = newBucket;
        }

        // Reinserta los datos, la función 'insert' actualizada se encargará del resto
        for (const auto& par : temp)
            insert(par.clave, par.valor);
    }

public:
    ExtendibleHash(int bucketSize) : globalDepth(1), bucketSize(bucketSize) {
        directory.resize(2);
        directory[0] = new Bucket(1);
        directory[1] = new Bucket(1);
    }
    ExtendibleHash() : ExtendibleHash(3) {} 

    // CAMBIO: Acepta string como clave y pair<int, int> como valor
    void insert(const string& clave, pair<int, int> valor) {
        int idx = hash(clave);
        Bucket* bucket = directory[idx];

        if (bucket->isFull(bucketSize)) {
            if (bucket->localDepth == globalDepth)
                doubleDirectory();
            splitBucket(idx);
            insert(clave, valor);  // reintenta
        } else {
            bucket->insert(clave, valor);
        }
    }

    // CAMBIO: Busca por string y devuelve un optional<pair<int, int>>
    optional<pair<int, int>> find(const string& clave) {
        int idx = hash(clave);
        return directory[idx]->find(clave);
    }

    void print() {
        cout << "\n=== Tabla Hash Extendible ===\n";
        cout << "Profundidad Global: " << globalDepth << "\n";
        map<Bucket*, bool> printed;

        for (int i = 0; i < directory.size(); ++i) {
            Bucket* b = directory[i];
            cout << bin(i, globalDepth) << " --> ";

            if (!printed[b]) {
                cout << "[ ";
                b->print();
                cout << "] (Prof. Local: " << b->localDepth << ")";
                printed[b] = true;
            } else {
                cout << "(apunta al bucket)";
            }
            cout << " --> " << b << "\n";
        }
        cout << "==============================\n\n";
    }

    void remove(const string& clave) {
        // 1. Encontrar el bucket donde debería estar la clave
        int idx = hash(clave);
        Bucket* bucket = directory[idx];
        bucket->remove(clave);
    }
};