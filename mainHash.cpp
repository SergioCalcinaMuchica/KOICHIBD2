#include "HashExtendido.h"

int main() {
    HashExtendido hash;

    // Insertamos claves repetidas y distintas
    hash.insertar("1", 20);
    hash.insertar("2", 21);
    hash.insertar("3", 22);
    hash.insertar("4", 23);
    hash.insertar("5", 24);
    hash.insertar("6", 25);
    
    hash.insertar("7", 20);
    hash.insertar("8", 21);
    hash.insertar("9", 22);
    hash.insertar("10", 23);
    hash.insertar("11", 24);
    hash.insertar("12", 25);

    // Mostramos estado del directorio y buckets
    hash.imprimirEstado();

    // Buscamos una clave específica
    vector<LBA> resultados = hash.buscar("11");
    cout << "Resultados para clave '11': ";
    for (int lba : resultados) {
        cout << lba << " ";
    }
    cout << endl;

    return 0;
}
