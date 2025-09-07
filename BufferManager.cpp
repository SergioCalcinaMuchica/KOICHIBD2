#include "BufferManager.h"
#include <iostream>
//buffer basico para manejar bloques de disco
BufferManager::BufferManager(Disco* d, MicroControlador* mc){
    disco=d;
    micro=mc;
    tamSector = disco->capSector;
    sectoresPorBloque = disco->sectoresPorBloque;
    bufferPool = new BufferPool(BUFFER_SIZE,this); // NUEVO
}

vector<char> BufferManager::cargarBloqueFisico(int LBA) {
    vector<char> bloqueCompleto;
    for (int i = 0; i < disco->sectoresPorBloque; i++) {
        int sectorLBA = (LBA*sectoresPorBloque) + i;
        micro->ObtenerRuta(sectorLBA);
        // Leer el contenido del sector desde el archivo
        vector<char> aux = disco->leerSector(micro->ruta);
        if(aux.size()!=0){
            bloqueCompleto.insert(bloqueCompleto.end(), aux.begin(), aux.end());
        }
    }
    return bloqueCompleto;
}

void BufferManager::escribirBloque(int LBA) {
    Bloque* bloquePtr = bufferPool->getBloque(LBA);
    if (!bloquePtr) {
        cout << "Error: intento de escribir un bloque no cargado (LBA=" << LBA << ").\n";
        return;
    }

    int offset = 0;
    vector<char>& bloqueCompleto = bloquePtr->datos;
    int tamTotal = bloqueCompleto.size();

    for (int i = 0; i < sectoresPorBloque; i++) {
        int sectorLBA = (LBA * sectoresPorBloque) + i;
        micro->ObtenerRuta(sectorLBA);

        int bytesRestantes = tamTotal - offset;
        int bytesAEscribir = (bytesRestantes >= tamSector) ? tamSector : bytesRestantes;

        vector<char> datosSector(
            bloqueCompleto.begin() + offset,
            bloqueCompleto.begin() + offset + bytesAEscribir
        );

        disco->escribirSector(datosSector, micro->ruta);
        offset += bytesAEscribir;
    }
}


Bloque* BufferManager::obtenerBloque(int LBA, char modo, bool pin) { // Lectura o Escritura
    int operacion_int;
    if (modo == 'L' || modo == 'l') {
        operacion_int = 0; // 0 para lectura
    } else if (modo == 'W' || modo == 'w') {
        operacion_int = 1; // 1 para escritura
    } else {
        // Manejar caso de modo inválido, quizás lanzar una excepción o un error
        std::cerr << "Error: Modo de operacion invalido '" << modo << "'. Se esperaba 'L' o 'W'.\n";
        return nullptr; // O manejar según la lógica de tu aplicación
    }
    return bufferPool->accederPagina(LBA, operacion_int, pin);
}

BufferManager::~BufferManager() {
    delete bufferPool;
    bufferPool = nullptr;
}

void BufferManager::liberarPag(int LBA) {
    bufferPool->liberarPagina(LBA);
}