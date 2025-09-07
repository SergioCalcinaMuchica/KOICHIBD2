#pragma once
#include <unordered_map>
#include <vector>
#include <queue>
#include <list>
#include <iostream>
#include <iomanip>
#include "Bloque.h"
using namespace std;

class BufferManager;

struct BufferEntry {
    int frame_id;
    int page_id; // LBA
    int operacion; // 0 = lectura, 1 = escritura
    int dirty;
    int pin_count;
    bool pin_fijo;
};

class BufferPool {
private:
    int max_frames;
    int next_frame_id = 0;
    list<int> lru_list;
    unordered_map<int, list<int>::iterator> lru_map;
    unordered_map<int, BufferEntry> buffer_map; // LBA -> BufferEntry
    unordered_map<int, Bloque> bloques;         // LBA -> Bloque
    vector<int> frame_pool;
    vector<queue<int>> operaciones;
    int hits = 0;
    int total_requests = 0;
    BufferManager* bufferManager;

public:
    BufferPool(int size, BufferManager* bm);
    void updateLRU(int page_id);
    bool PaginaReemplazar();
    void liberarPagina(int LBA);
    bool loadPage(int page_id, int operacion, bool pin_fijo = false);
    Bloque* getBloque(int page_id);
    void printBuffer() const;
    void printLRU() const;
    void printHitRate() const;
    string operacionToString(int op) const; // Se agregó 'const' aquí
    void imprimirOperaciones();
    Bloque* accederPagina(int LBA, int operacion, bool pin_fijo = false);
    void setPinFijo(int page_id, bool pin);
    void imprimirPagina(int page_id);
};
