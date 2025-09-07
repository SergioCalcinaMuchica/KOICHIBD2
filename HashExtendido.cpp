#include "HashExtendido.h"

HashExtendido::HashExtendido(){
    globalDepth = 1;
    directorio.resize(2);
    directorio[0] = new Bucket(1);
    directorio[1] = new Bucket(1);
}

size_t HashExtendido::funcionHash(const string& clave){
    return hash<string>{}(clave);
}

string HashExtendido::obtenerPostfijo(size_t valorHash, int bits) {
    string binario = bitset<64>(valorHash).to_string();
    return binario.substr(64-bits, bits);
}

void HashExtendido::insertar(const string& clave, LBA lba){
    size_t hashVal = funcionHash(clave);
    string postfijo = obtenerPostfijo(hashVal, globalDepth);
    int indice = stoi(postfijo, nullptr,2);
    Bucket* bucket = directorio[indice];

    if(!bucket->estaLleno()){
        bucket->insertar(clave,lba);
        return;
    }
    dividirBucket(indice);
    insertar(clave,lba);
}

void HashExtendido::dividirBucket(int indice) {
    Bucket* viejoBucket = directorio[indice];
    int oldLocalDepth = viejoBucket->localDepth;

    vector<pair<string, LBA>> paraReinsertar = viejoBucket->entradas;
    viejoBucket->entradas.clear();

    if (oldLocalDepth == globalDepth) {
        int oldSize = 1 << globalDepth;
        globalDepth++;
        int newSize = 1 << globalDepth;
        directorio.resize(newSize);
        for (int i = 0; i < oldSize; ++i) {
            directorio[i + oldSize] = directorio[i];
        }
    }

    Bucket* nuevoBucket = new Bucket(oldLocalDepth + 1);

    viejoBucket->localDepth = oldLocalDepth + 1; 
    int base_index_for_split_segment = indice & ((1 << oldLocalDepth) - 1);

    for (int i = 0; i < (1 << globalDepth); ++i) {
        if ((i & ((1 << oldLocalDepth) - 1)) == base_index_for_split_segment) {
            if (((i >> oldLocalDepth) & 1) == 0) {
                directorio[i] = viejoBucket;
            } else {
                directorio[i] = nuevoBucket;
            }
        }
    }
    for (const auto& [clave, lba] : paraReinsertar) {
        insertar(clave, lba);
    }
}


vector<LBA> HashExtendido::buscar(const string& clave){
    size_t hashVal = funcionHash(clave);
    string postfijo = obtenerPostfijo(hashVal, globalDepth);
    int indice = stoi(postfijo, nullptr, 2);
    Bucket* bucket = directorio[indice];
    return bucket->buscar(clave);
}

void HashExtendido::imprimirEstado() {
    cout << "===== ESTADO DEL HASH EXTENDIDO =====" << endl;
    cout << "Global Depth (GD): " << globalDepth << endl;

    unordered_map<Bucket*, int> bucketIDs;
    int nextID = 0;

    for (size_t i = 0; i < directorio.size(); ++i) {
        string bin = bitset<16>(i).to_string().substr(16 - globalDepth);
        Bucket* b = directorio[i];

        if (bucketIDs.find(b) == bucketIDs.end()) {
            bucketIDs[b] = nextID++;
        }

        cout << "Directorio [" << bin << "] -> Bucket ID " << bucketIDs[b]
             << " (LD = " << b->localDepth << ")" << endl;
    }

    cout << "\nContenido de Buckets:\n";
    for (auto& [bucket, id] : bucketIDs) {
        cout << "Bucket ID " << id << " (LD = " << bucket->localDepth << "):" << endl;
        for (auto& [clave, lba] : bucket->entradas) {
            cout << "  Clave = " << clave << ", LBA = " << lba << endl;
        }
        cout << endl;
    }
}

HashExtendido::~HashExtendido() {
    unordered_set<Bucket*> liberados;

    for (Bucket* b : directorio) {
        if (liberados.find(b) == liberados.end()) {
            delete b;
            liberados.insert(b);
        }
    }
}