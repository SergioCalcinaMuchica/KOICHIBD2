// BufferPool.h
#pragma once

#include <iostream>
#include <limits>       // Para numeric_limits
#include <queue>        // Para operaciones pendientes
#include <unordered_map> // Para buffer_map, page_to_frame, bloques
#include <vector>       // Para frame_to_page, use_bit
#include <iomanip>      // Para std::fixed y std::setprecision en printHitRate

#include "Bloque.h" // Asegúrate de que Bloque.h está en el mismo directorio o accesible

using namespace std;
// Forward declaration: Le dice al compilador que BufferManager es una clase que existe
class BufferManager;

// Estructura para almacenar información de cada entrada en el buffer
struct BufferEntry {
    int frame_id;
    int page_id; 
    int operacion;   // 0 = lectura, 1 = escritura
    int dirty;       // 0 = no sucio, 1 = sucio
    int pin_count;  
    bool pin_fijo;  
};

class BufferPool {
private:
    int max_frames;
    unordered_map<int, BufferEntry> buffer_map; // page_id -> BufferEntry (información de la página)
    unordered_map<int, int> page_to_frame;      // page_id -> frame_id (mapeo rápido)
    vector<int> frame_to_page;                  // frame_id -> page_id (mapeo inverso)
    vector<bool> use_bit;                      // Bit de uso para el algoritmo Clock por frame
    int clock_hand;                             // Puntero de la manecilla del Clock
    vector<queue<int>> operaciones; // Cola de operaciones por frame (ej. LBA de página a leer/escribir)
    int hits;           // Número de aciertos (página encontrada en buffer)
    int total_requests; // Número total de solicitudes de páginas

    BufferManager* bufferManager;
    unordered_map<int, Bloque> bloques; // LBA -> Objeto Bloque (datos reales de la página)
    bool PaginaReemplazo(); // Lógica de desalojo para el algoritmo Clock
    std::string operacionToString(int op) const; // Función auxiliar para convertir int de operación a string

public:
    BufferPool(int size, BufferManager* bm);
    bool CargarPagina(int page_id, int operacion, bool pin_fijo = false);
    void liberarPagina(int LBA); // Libera una página decrementando su pin_count
    Bloque* getBloque(int page_id); // Obtiene un puntero al objeto Bloque cargado
    Bloque* accederPagina(int LBA, int operacion, bool pin_fijo = false);
    void setPinFijo(int page_id, bool value);

    // Métodos de impresión y estadísticas
    void imprimirBuffer() const;
    void imprimirPagina(int page_id);
    void imprimirHit() const;
    void imprimirOperaciones() const;
};