// BufferPool.cpp
#include "BufferPool.h"
#include "BufferManager.h"
#include "Bloque.h"

BufferPool::BufferPool(int size, BufferManager* bm) : max_frames(size), bufferManager(bm) {
    for (int i = 0; i < size; ++i)
        frame_pool.push_back(i);
    operaciones.resize(size);
}

void BufferPool::updateLRU(int page_id) {
    if (lru_map.count(page_id)) {
        lru_list.erase(lru_map[page_id]);
    }
    lru_list.push_front(page_id);
    lru_map[page_id] = lru_list.begin();
}
/*
bool BufferPool::PaginaReemplazar() {
    while (true) {
        bool alguna_no_fija = false;

        // Iterar desde el menos reciente hasta el más reciente
        for (auto it = lru_list.rbegin(); it != lru_list.rend(); ++it) {
            int candidate = *it;
            BufferEntry& entry = buffer_map[candidate];

            if (!entry.pin_fijo) { // Si la página no está fijada permanentemente
                alguna_no_fija = true;

                if (entry.pin_count == 0) { // Si la página no está siendo utilizada (pin_count es 0)
                    if (entry.dirty) {
                        cout << "Escribiendo pagina " << candidate << " al disco (dirty).\n";
                        bufferManager->escribirBloque(candidate); // ¡GRABAR EN DISCO!
                    } else {
                        cout << "Descartando pagina limpia " << candidate << ".\n";
                    }

                    // Eliminar de todas las estructuras del buffer
                    lru_list.erase(next(it).base()); // Eliminar del LRU list (necesita .base() para reverse_iterator)
                    lru_map.erase(candidate);
                    buffer_map.erase(candidate);
                    bloques.erase(candidate); // ¡Eliminar también el objeto Bloque!

                    return true; // Página desalojada con éxito
                }

                // Manejo de operaciones pendientes (adaptado de tu compañero)
                if (!operaciones[entry.frame_id].empty()) {
                    // No se usa Last_operacion directamente, solo el front para preguntar
                    cout << "Deseas finalizar proceso de la pagina " << entry.page_id
                         << " ? (s/n): ";
                    char respuesta;
                    cin >> respuesta;
                    if (respuesta == 's' || respuesta == 'S') {
                        operaciones[entry.frame_id].pop(); // Finaliza la operación
                        entry.pin_count--; // Decrementa pin_count (asumiendo que una op equivale a un pin)

                        // Si la operación anterior fue escritura (1), preguntar si guardar
                        if (entry.dirty == 1) { // Verifica si el bloque está marcado como dirty
                            cout << "Deseas guardar los cambios de la pagina " << entry.page_id << " (s/n)? ";
                            cin >> respuesta;
                            if (respuesta == 's' || respuesta == 'S') {
                                cout << "Guardando pagina " << entry.page_id << ".\n";
                                bufferManager->escribirBloque(candidate); // Guarda explícitamente si el usuario lo pide
                                entry.dirty = 0; // Se marca como limpio después de guardar
                            } else {
                                cout << "Descartando cambios en pagina " << entry.page_id << ".\n";
                                entry.dirty = 0; // Se descartan los cambios, se marca como limpio
                            }
                        }
                    }
                }
            }
        }

        if (!alguna_no_fija) {
            cout << "No se pudo evictar ninguna pagina. Todas estan fijadas permanentemente o tienen pin_count > 0.\n";
            return false;
        }
        cout << "Reintentando eviccion luego de posibles liberaciones...\n";
    }
}
*/

bool BufferPool::PaginaReemplazar() {
    while (true) {
        bool alguna_no_fija = false;

        // Iterar desde el menos reciente hasta el más reciente
        for (auto it = lru_list.rbegin(); it != lru_list.rend(); ++it) {
            int candidate = *it;
            BufferEntry& entry = buffer_map[candidate];

            // Manejo de operaciones pendientes (aunque esté fijada)
            if (!operaciones[entry.frame_id].empty() && entry.pin_count > 0) {
                cout << "Deseas finalizar proceso de la pagina " << entry.page_id
                     << " ? (s/n): ";
                char respuesta;
                cin >> respuesta;
                if (respuesta == 's' || respuesta == 'S') {
                    operaciones[entry.frame_id].pop();
                    entry.pin_count--;
                    cout << "Proceso finalizado. Pin count ahora = " << entry.pin_count << "\n";

                    // Si la operación anterior fue escritura y la página sigue dirty
                    if (entry.dirty == 1) {
                        cout << "Deseas guardar los cambios de la pagina " << entry.page_id << " (s/n)? ";
                        cin >> respuesta;
                        if (respuesta == 's' || respuesta == 'S') {
                            cout << "Guardando pagina " << entry.page_id << ".\n";
                            bufferManager->escribirBloque(candidate);
                            entry.dirty = 0;
                        } else {
                            cout << "Descartando cambios en pagina " << entry.page_id << ".\n";
                            entry.dirty = 0;
                        }
                    }
                }
            }

            // Solo si la página no está fijada y no está en uso, se puede desalojar
            if (!entry.pin_fijo) {
                alguna_no_fija = true;

                if (entry.pin_count == 0) {
                    if (entry.dirty) {
                        cout << "Escribiendo pagina " << candidate << " al disco (dirty).\n";
                        bufferManager->escribirBloque(candidate);
                    } else {
                        cout << "Descartando pagina limpia " << candidate << ".\n";
                    }

                    // Eliminar de todas las estructuras del buffer
                    lru_list.erase(next(it).base());
                    lru_map.erase(candidate);
                    buffer_map.erase(candidate);
                    bloques.erase(candidate);

                    return true;
                }
            }
        }

        if (!alguna_no_fija) {
            cout << "No se pudo evictar ninguna pagina. Todas estan fijadas permanentemente o tienen pin_count > 0.\n";
            return false;
        }

        cout << "Reintentando eviccion luego de posibles liberaciones...\n";
    }
}


bool BufferPool::loadPage(int page_id, int operacion, bool pin_fijo) {
    total_requests++;

    if (buffer_map.count(page_id)) { // Cache Hit
        hits++;
        BufferEntry& entry = buffer_map[page_id];
        entry.pin_count++;
        entry.operacion = operacion; // Actualiza la última operación registrada
        if (operacion == 1) { // Si es escritura, marcar como dirty
            entry.dirty = 1;
        }
        operaciones[entry.frame_id].push(operacion); // Agrega la operación a la cola
        cout << "HIT: Pagina " << page_id
             << " ya esta cargada. Pin count ahora = " << entry.pin_count << "\n";
        updateLRU(page_id);
        return true;
    }

    // Cache Miss: Intentar cargar la página
    if ((int)buffer_map.size() >= max_frames) { // Buffer lleno
        bool evicted = PaginaReemplazar(); // Intentar desalojar una página

        // Si no se pudo desalojar inmediatamente, entra en un bucle para intentar liberar espacio
        while (!evicted && (int)buffer_map.size() >= max_frames) {
            if (lru_list.empty()) {
                cout << "Buffer lleno y no hay paginas disponibles para eviccion. No se puede cargar.\n";
                return false;
            }

            // Buscar una página con pin_fijo para preguntar al usuario si la despinea
            bool fixed_page_found = false;
            for (auto it = lru_list.rbegin(); it != lru_list.rend(); ++it) {
                int lru_page = *it;
                BufferEntry& entry = buffer_map[lru_page];

                if (entry.pin_fijo) {
                    fixed_page_found = true;
                    cout << "La pagina LRU (" << lru_page << ") tiene pin fijo.\n";
                    cout << "Deseas despinear esta pagina? (s/n): ";
                    char respuesta;
                    cin >> respuesta;
                    if (respuesta == 's' || respuesta == 'S') {
                        entry.pin_fijo = false;
                        cout << "Se ha despineado la pagina " << lru_page << ".\n";
                        evicted = PaginaReemplazar(); // Reintentar desalojo
                        if (evicted) break; // Si se desalojó, salir del bucle de reintentos
                    }
                }
            }

            if (!evicted && !fixed_page_found) {
                 cout << "No se pudo liberar espacio en el buffer. No hay paginas fijas que se puedan despinear y todas las no fijas tienen pin_count > 0.\n";
                 return false;
            }
             if (!evicted && fixed_page_found) {
                // Si se encontró una fija pero el usuario no la despineó o no se pudo desalojar aun
                cout << "No se pudo liberar espacio en el buffer despues de intentar despinear. Reintentando busqueda.\n";
            }
        }
    }

    // Encontrar un frame disponible (el menos ocupado o el primero libre)
    int assigned_frame = -1;
    for (int i = 0; i < max_frames; ++i) {
        bool ocupado = false;
        for (const auto& pair : buffer_map) { // Iterar sobre buffer_map para ver frames ocupados
            if (pair.second.frame_id == i) {
                ocupado = true;
                break;
            }
        }
        if (!ocupado) {
            assigned_frame = i;
            break;
        }
    }

    // Cargar el bloque físico del disco
    vector<char> datos_bloque = bufferManager->cargarBloqueFisico(page_id);
    Bloque new_bloque(page_id, datos_bloque);

    // Crear y añadir nueva entrada al buffer
    BufferEntry entry = {assigned_frame, page_id, operacion,
                         (operacion == 1) ? 1 : 0, // dirty
                         1, // pin_count inicial
                         pin_fijo};

    buffer_map[page_id] = entry;
    bloques.emplace(page_id, new_bloque); // Añadir el objeto Bloque al mapa
    updateLRU(page_id);
    operaciones[entry.frame_id].push(operacion); // Agrega la operación a la cola
    cout << "MISS: Cargada pagina " << page_id << " en frame " << assigned_frame
         << ".\n";

    return true;
}

void BufferPool::printBuffer() const {
    cout << "\n== Estado del Buffer ==\n";
    cout << "FRAME\tPAGE\tOP\tDIRTY\tPIN_CNT\tPIN_FIJO\n";
    vector<const BufferEntry *> ordenado(max_frames, nullptr);
    for (const auto &[_, entry] : buffer_map) {
        ordenado[entry.frame_id] = &entry;
    }
    for (int i = 0; i < max_frames; ++i) {
        if (ordenado[i]) {
            const BufferEntry *e = ordenado[i];
            cout << e->frame_id << "\t" << e->page_id << "\t"
                 << operacionToString(e->operacion) << "\t" << e->dirty << "\t" // Usa operacionToString
                 << e->pin_count << "\t";

            if (e->pin_fijo) {
                cout << "Si";
            } else {
                cout << "No";
            }
            cout << "\n";
        } else {
            cout << i << "\t<vacio>\n";
        }
    }
}

void BufferPool::printLRU() const {
    cout << "\n== Lista LRU (mas reciente -> menos reciente) "
         << "==\n";
    if (lru_list.empty()) {
        cout << "La lista LRU esta vacia.\n";
        return;
    }
    for (int page_id : lru_list) {
        // Verifica si la página existe en buffer_map antes de acceder a ella
        auto it = buffer_map.find(page_id);
        bool is_fixed = false;
        if (it != buffer_map.end()) {
             is_fixed = it->second.pin_fijo;
        } else {
            cout << "-> Error: Pagina " << page_id << " en LRU pero no en buffer_map! ";
            continue;
        }
        
        if (is_fixed) {
            cout << "->" << page_id << " ";
        } else {
            cout << "-> " << page_id << " ";
        }
    }
    cout << "\n";
}

void BufferPool::printHitRate() const {
    cout << "\n== Hit Rate ==\n";
    cout << "Hits: " << hits << " / " << total_requests << " = "
         << (total_requests == 0 ? 0.0 : (double)hits / total_requests) << "\n";
}

string BufferPool::operacionToString(int op) const { // Implementación con 'const'
    switch (op) {
    case 0:
        return "L"; // Lectura
    case 1:
        return "W"; // Escritura
    default:
        return "?";
    }
}

void BufferPool::imprimirOperaciones() {
    cout << "\n== Operaciones pendientes por frame ==\n";
    for (size_t i = 0; i < operaciones.size(); ++i) {
        cout << "   Frame " << i << ": ";
        queue<int> copia = operaciones[i]; // Copia la cola para no modificar la original al imprimir
        while (!copia.empty()) {
            cout << operacionToString(copia.front()) << " ";
            copia.pop();
        }
        cout << "\n";
    }
}

void BufferPool::liberarPagina(int LBA) {
    if (buffer_map.count(LBA)) {
        BufferEntry& entry = buffer_map[LBA];
        if (entry.pin_count > 0) {
            entry.pin_count--;
            cout << "Pagina " << LBA << " liberada. Pin count ahora = " << entry.pin_count << endl;

            // === INICIO DE LA MODIFICACIÓN ===
            // Si hay operaciones pendientes para este frame, quitar una de la cola.
            // Asumimos que cada "liberarPagina" corresponde a la finalización de una operación.
            if (!operaciones[entry.frame_id].empty()) {
                int finished_op = operaciones[entry.frame_id].front(); // Obtener el tipo de operación que se "finaliza"
                operaciones[entry.frame_id].pop(); // Remover la operación de la cola

                cout << "Se finalizo una operacion (" << operacionToString(finished_op) << ") para el frame " << entry.frame_id << ".\n";

                // Si la operación finalizada era una escritura y el pin_count llega a 0,
                // podríamos preguntar si desea guardar, o simplemente dejar que evictPage lo maneje.
                // Como tu evictPage ya tiene la lógica de preguntar si guardar si está dirty,
                // y la de tu compañero también, es mejor no duplicar aquí.
                // La flag 'dirty' ya se setea en loadPage si la operación es de escritura.
                // Si la página queda dirty y pin_count=0, evictPage se encargará.
            } else {
                cout << "Advertencia: La pagina " << LBA << " liberada, pero no hay operaciones pendientes en la cola del frame " << entry.frame_id << ".\n";
            }
            // === FIN DE LA MODIFICACIÓN ===

        } else {
            cout << "Pagina " << LBA << " ya tiene pin count de 0. No se puede liberar mas." << endl;
        }
    } else {
        cout << "Pagina " << LBA << " no se encuentra en el buffer." << endl;
    }
}

Bloque* BufferPool::getBloque(int page_id) {
    if (bloques.count(page_id)) {
        return &bloques.at(page_id); // Usar .at() para chequeo de límites, o []
    }
    return nullptr;
}

Bloque* BufferPool::accederPagina(int LBA, int operacion, bool pin_fijo){ 
    loadPage(LBA, operacion, pin_fijo);
    return getBloque(LBA);
}

void BufferPool::setPinFijo(int page_id, bool value) {
    if (buffer_map.count(page_id)) {
        buffer_map[page_id].pin_fijo = value;
        cout << "Pagina " << page_id
             << " ahora tiene pin fijo = " << (value ? "Si" : "No") << ".\n";
    } else {
        cout << "Pagina " << page_id << " no se encuentra en el buffer." << endl;
    }
}

void BufferPool::imprimirPagina(int page_id) {
    if (buffer_map.count(page_id) && bloques.count(page_id)) {
        const BufferEntry& entry = buffer_map[page_id];
        const Bloque& bloque = bloques[page_id];
        cout << "\n== Contenido de la Pagina ==\n";
        cout << "Frame ID: " << entry.frame_id << endl;
        cout << "Page ID: " << entry.page_id << endl;
        cout << "Operacion: " << operacionToString(entry.operacion) << endl;
        cout << "Dirty: " << entry.dirty << endl;
        cout << "Pin Count: " << entry.pin_count << endl;
        cout << "Pin Fijo: " << (entry.pin_fijo ? "Si" : "No") << endl;
        cout << "Datos:\n";
        for (char c : bloque.datos) {
            cout << c;
        }
        cout << endl;
    } else {
        cout << "La pagina " << page_id << " no esta cargada en el buffer.\n";
    }
}