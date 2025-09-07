#include <iostream>
#include <vector>
#include <bitset>
#include <cmath>
#include <map>
using namespace std;

struct Bucket {
    int localDepth;
    vector<int> values;

    Bucket(int depth) : localDepth(depth) {}

    bool isFull(int maxSize) const {
        return values.size() >= maxSize;
    }

    void insert(int val) {
        values.push_back(val);
    }

    void print() const {
        for (int v : values) cout << v << " ";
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

        vector<int> tempValues = oldBucket->values;
        oldBucket->values.clear();

        int mask = 1 << oldLocalDepth;
        for (int i = 0; i < directory.size(); ++i) {
            if (directory[i] == oldBucket && (i & mask)) {
                directory[i] = newBucket;
            }
        }

        for (int val : tempValues)
            insert(val);
    }

public:
    ExtendibleHash(int bucketSize) : globalDepth(1), bucketSize(bucketSize) {
        directory.resize(2);
        directory[0] = new Bucket(1);
        directory[1] = new Bucket(1);
    }

    void insert(int key) {
        int idx = hash(key);
        Bucket* bucket = directory[idx];

        if (bucket->isFull(bucketSize)) {
            if (bucket->localDepth == globalDepth)
                doubleDirectory();
            splitBucket(idx);
            insert(key);  // reintenta la inserción
        } else {
            bucket->insert(key);
        }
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
                cout << "] (Profundidad Local: " << b->localDepth << ")";
                printed[b] = true;
            } else {
                cout << "(apunta al bucket)";
            }
            cout << " --> " << b << endl;
        }
        cout << "==============================\n\n";
    }
};

int main() {
    int bucketSize;
    cout << "Ingrese el número máximo de elementos por bucket: ";
    cin >> bucketSize;

    ExtendibleHash hashTable(bucketSize);

    while (true) {
        cout << "\n1. Insertar valor\n2. Mostrar tabla\n3. Salir\nOpción: ";
        int op, val;
        cin >> op;

        if (op == 1) {
            cout << "Valor a insertar: ";
            cin >> val;
            hashTable.insert(val);
        } else if (op == 2) {
            hashTable.print();
        } else if (op == 3) {
            break;
        } else {
            cout << "Opción inválida.\n";
        }
    }

    return 0;
}