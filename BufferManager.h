#pragma once
#include "DISCO.h"
#include "MicroControlador.h"
#include "Bloque.h"
#include "BufferPool.h"
#include <vector>
#include <unordered_map>
constexpr int BUFFER_SIZE = 10;
using namespace std;
class BufferManager {
public:
    Disco* disco;
    BufferPool* bufferPool;
    MicroControlador* micro;
    int tamSector;
    int sectoresPorBloque;

    BufferManager(Disco* d, MicroControlador* mc);
    vector<char> cargarBloqueFisico(int LBA);
    void escribirBloque(int LBA);

    Bloque* obtenerBloque(int LBA, char modo, bool pin);  // modo: 'L' o 'E'
    void liberarPag(int LBA);
    ~BufferManager();
};
