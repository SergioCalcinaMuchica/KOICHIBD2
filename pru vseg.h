#include <iostream>
#include <vector>
#include <bitset>
#include <cmath>
#include <map>
#include <optional>

using namespace std;

struct Par {
    int clave;
    int valor;
    Par(int c, int v) : clave(c), valor(v) {}
};

struct Bucket {
    int localDepth;
    vector<Par> datos;

    Bucket(int depth) : localDepth(depth) {}

    bool isFull(int maxSize) const {
        return datos.size() >= maxSize;
    }

    void insert(int clave, int valor) {
        // Si ya existe, actualizar
        for (auto& par : datos) {
            if (par.clave == clave) {
                par.valor = valor;
                return;
            }
        }
        datos.emplace_back(clave, valor);
    }

    optional<int> find(int clave) const {
        for (const auto& par : datos) {
            if (par.clave == clave)
                return par.valor;
        }
        return nullopt;
    }

    void print() const {
        for (const auto& par : datos)
            cout << "(" << par.clave << ", " << par.valor << ") ";
    }
};

class ExtendibleHash {
private:
    int globalDepth;
    int bucketSize;
    vector<Bucket*> directory;

    int hash(int key) const {
        return key & ((1 << globalDepth) - 1);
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

    void insert(int clave, int valor) {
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

    optional<int> find(int clave) {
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
};

/*int main() {
    int bucketSize;
    cout << "Ingrese el número máximo de elementos por bucket: ";
    cin >> bucketSize;

    ExtendibleHash hashTable(bucketSize);

    while (true) {
        cout << "\n1. Insertar valor\n2. Buscar clave\n3. Mostrar tabla\n4. Salir\nOpción: ";
        int op;
        cin >> op;

        if (op == 1) {
            int clave, valor;
            cout << "Clave (entero): ";
            cin >> clave;
            cout << "Valor (entero): ";
            cin >> valor;
            hashTable.insert(clave, valor);
        } else if (op == 2) {
            int clave;
            cout << "Clave a buscar: ";
            cin >> clave;
            auto resultado = hashTable.find(clave);
            if (resultado)
                cout << "Valor encontrado: " << *resultado << "\n";
            else
                cout << "Clave no encontrada.\n";
        } else if (op == 3) {
            hashTable.print();
        } else if (op == 4) {
            break;
        } else {
            cout << "Opción inválida.\n";
        }
    }

    return 0;
}
*/