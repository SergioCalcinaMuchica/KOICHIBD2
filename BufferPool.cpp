#include <algorithm>
#include <limits>
#include <iostream>
#include "BufferPool.h"
#include "BufferManager.h" 
#include "Bloque.h"       

BufferPool::BufferPool(int size, BufferManager* bm)
    : max_frames(size), bufferManager(bm), hits(0), total_requests(0), clock_hand(0) {
    frame_to_page.resize(max_frames, -1);
    use_bit.resize(max_frames, false); 
    operaciones.resize(max_frames);  
}

// Pagina victima
bool BufferPool::PaginaReemplazo() {
    int initial_clock_hand = clock_hand; // Para detectar si todas las páginas están bloqueadas tras un ciclo completo
    char user_choice;

    //std::cout << "\nIniciando proceso de desalojo (Algoritmo Clock)...\n"; COM
    //std::cout << "Manecilla inicia en Frame ID: " << clock_hand << "\n"; COM

    // Bucle para buscar un candidato evictable. Puede dar múltiples vueltas.
    while (true) {
        int candidate_page_id = frame_to_page[clock_hand];
        if (candidate_page_id == -1) {
            std::cout << "  [ADVERTENCIA] evictPage llamado con frame vacio en clock_hand. Esto no deberia ocurrir si loadPage funciona correctamente.\n";
            return true; // Se encontró un frame vacío (situación inesperada pero manejada)
        }

        // Frame ocupado
        BufferEntry& entry = buffer_map.at(candidate_page_id);
        /* COM
        std::cout << "  Manecilla en el Frame ID: " << clock_hand
                  << " (Pagina " << candidate_page_id << ", PinCount: " << entry.pin_count
                  << ", UseBit: " << (use_bit[clock_hand] ? "1" : "0")
                  << ", PinFijo: " << (entry.pin_fijo ? "Si" : "No") << ")\n";
        */
        if (entry.pin_count == 0 && !entry.pin_fijo) {
            // Candidato ideal: PinCount = 0 y NO PinFijo
            if (use_bit[clock_hand]) {
                // UseBit = 1: Dar segunda oportunidad
                //std::cout << "  Pagina " << candidate_page_id << " (PinCount=0, No PinFijo, UseBit=1) -> Dando segunda oportunidad. Limpiando UseBit.\n"; COM
                use_bit[clock_hand] = false; // Limpiar el bit de uso
            } else {
                // UseBit = 0: ¡Evictar!
                //std::cout << "  Pagina " << candidate_page_id << " (PinCount=0, No PinFijo, UseBit=0) -> ¡Candidata para desalojo!\n"; COM

                if (entry.dirty) {
                    std::cout << "  Pagina " << candidate_page_id << " esta sucia. Desea escribirla a disco? (s/n): ";
                    std::cin >> user_choice;
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    if (user_choice == 's' || user_choice == 'S') {
                        std::cout << "  Escribiendo pagina " << candidate_page_id << " al disco...\n";
                        bufferManager->escribirBloque(candidate_page_id);
                        entry.dirty = 0; // Se marca como limpia después de escribir
                        std::cout << "  Pagina escrita y marcada como limpia.\n";
                    } else {
                        std::cout << "  Pagina sucia no escrita a disco. Se perderan los cambios.\n";
                    }
                } else {
                    //std::cout << "  Pagina " << candidate_page_id << " esta limpia. Descartando...\n"; COM
                }

                // Realizar desalojo
                //std::cout << "  Desalojando pagina " << candidate_page_id << " del buffer.\n"; COM
                bloques.erase(candidate_page_id);
                buffer_map.erase(candidate_page_id);
                page_to_frame.erase(candidate_page_id);
                frame_to_page[clock_hand] = -1; // Marca el frame como vacío
                use_bit[clock_hand] = false;    // Resetear use_bit para el frame

                // Limpiar la cola de operaciones del frame desalojado
                while (!operaciones[entry.frame_id].empty()) {
                    operaciones[entry.frame_id].pop();
                }
                //std::cout << "  Desalojo exitoso. Frame ID " << clock_hand << " ahora esta disponible.\n"; COM
                return true; // Desalojo exitoso
            }
        }else if(entry.pin_fijo && entry.pin_count==0 && use_bit[clock_hand]==false){
            cout<<"Se omitio pagina pineada: "<<entry.page_id<<endl;
        }else {
            if (use_bit[clock_hand] && entry.pin_count==1) {
                // PinCount 1 y RefBut 1
                std::cout<<"Desea terminar proceso de la pagina: "<<entry.page_id<<") (s/S):?";
                char mjg;
                cin>>mjg;
                if(mjg=='s'||mjg=='S'){
                    use_bit[clock_hand] = false;
                    entry.pin_count--;
                }
                if(operaciones[entry.frame_id].front()==1){
                    cout<<"Proceso de"<< entry.page_id << " se terminara. Desea guardar? (s/S)";
                    char sr;
                    cin>>sr;
                    if(sr=='s' || sr=='S'){
                        bufferManager->escribirBloque(candidate_page_id);
                        entry.dirty=0;
                        std::cout << "    Pagina escrita y marcada como limpia.\n";
                    }else{
                        std::cout << "    Pagina sucia no escrita a disco. Se perderan los cambios.\n";
                    }
                    operaciones[entry.frame_id].pop();
                }else{
                    operaciones[entry.frame_id].pop();
                }
            } else {
                //PinCount>1 o PinFijo=true y UseBit=1 No se puede desalojar pero hay q disminuir
                std::cout << "    (UseBit=0) -> No se puede desalojar. ¿Desea intentar terminar el proceso asociado?\n";
                std::cout << "    Esto decrementa PinCount y libera una operacion. (s/n): ";
                std::cin >> user_choice;
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

                if (user_choice == 's' || user_choice == 'S') {
                    if (entry.pin_count > 0) {
                         entry.pin_count--;
                        if (!operaciones[entry.frame_id].empty()) {
                            operaciones[entry.frame_id].pop();
                            std::cout << "    Operacion asociada terminada. PinCount decrementado a " << entry.pin_count << ".\n";
                        } else {
                            std::cout << "    No hay operaciones pendientes para terminar. PinCount decrementado a " << entry.pin_count << ".\n";
                        }
                    } else {
                        std::cout << "    PinCount ya es 0. No hay procesos que terminar para esta pagina.\n";
                    }

                    if (entry.dirty) {
                        std::cout << "    Pagina " << candidate_page_id << " esta sucia. Desea escribirla a disco? (s/n): ";
                        std::cin >> user_choice;
                        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                        if (user_choice == 's' || user_choice == 'S') {
                            std::cout << "    Escribiendo pagina " << candidate_page_id << " al disco...\n";
                            bufferManager->escribirBloque(candidate_page_id);
                            entry.dirty = 0;
                            std::cout << "    Pagina escrita y marcada como limpia.\n";
                        } else {
                            std::cout << "    Pagina sucia no escrita a disco. Se perderan los cambios.\n";
                        }
                    }
                } else {
                    std::cout << "    Proceso no terminado. La pagina permanece en su estado actual.\n";
                }
            }
        }

        clock_hand = (clock_hand + 1) % max_frames;

        if (clock_hand == initial_clock_hand) {
            //std::cout << "\\033[31mADVERTENCIA: Se ha completado un ciclo completo del buffer y no se ha encontrado ninguna pagina para desalojar.\n"; COM
            //std::cout << "Esto puede significar que todas las paginas estan pineadas, o el usuario ha cancelado todos los desalojos disponibles.\033[0m\\n"; COM
            
            bool all_pinned = true;
            for (int i = 0; i < max_frames; ++i) {
                int pid = frame_to_page[i];
                if (pid != -1) {
                    const BufferEntry& e = buffer_map.at(pid);
                    if (!e.pin_fijo) {
                        all_pinned = false; // Se encontró al menos una página no pineada
                        break;
                    }
                } else {
                    all_pinned = false; // Hay un frame vacío, no todas están pineadas
                    break;
                }
            }

            if (all_pinned) {
                std::cout << "\\033[31mERROR: Todas las paginas en el buffer estan pineadas (pin_count > 0 o pin_fijo=true). No es posible desalojar ninguna pagina.\\033[0m\\n";
                return false; // No se puede desalojar ninguna página
            }
        }
    }
}

// Convierte el entero de operación a una cadena legible
std::string BufferPool::operacionToString(int op) const {
    if (op == 0) return "L";
    if (op == 1) return "E";
    return "Desconocida";
}

// =========================================================
// Métodos Públicos
// =========================================================

// Carga una página en el buffer pool
bool BufferPool::CargarPagina(int page_id, int operacion, bool pin_fijo) {
    total_requests++;
    //std::cout << "\nSolicitud para cargar/acceder Pagina: " << page_id << " (Operacion: " << operacionToString(operacion) << ")\n"; COM
    // 1. Verificar si la página ya está en el buffer (HIT)
    if (buffer_map.count(page_id)) {
        hits++;
        BufferEntry& entry = buffer_map.at(page_id);
        // Bloque& bloque = bloques.at(page_id); // Acceder al bloque para posible actualización de datos

        entry.pin_count++;
        entry.pin_fijo = pin_fijo; // Actualizar pin_fijo si cambia
        use_bit[entry.frame_id] = true; // Se le da una segunda oportunidad al ser accedida
        operaciones[entry.frame_id].push(operacion); // Añadir la nueva operación

        // Si la operación es de escritura, marcar como dirty AHORA.
        // Asumimos que un acceso de escritura a una página ya cargada implica modificación.
        if (operaciones[entry.frame_id].front()==1 && entry.dirty==1) {
            entry.dirty = 1;
            //std::cout << "  Pagina " << page_id << " ya en buffer (HIT). PinCount incrementado a " << entry.pin_count << ". Marcada como sucia (por operacion de escritura).\n"; COM
        } else {
            //std::cout << "  Pagina " << page_id << " ya en buffer (HIT). PinCount incrementado a " << entry.pin_count << ".\n"; COM
        }
        return true; // Página ya estaba cargada
    }

    // 2. MISS: La página no está en el buffer.

    int frame_to_use = -1; // Inicializar a -1 para indicar que no se ha encontrado un frame
    //std::cout << "  Pagina " << page_id << " no encontrada en buffer (MISS).\n"; COM

    // Primero, buscar un frame vacío directamente si el buffer no está lleno
    if (buffer_map.size() < max_frames) {
        //std::cout << "  Buffer no lleno. Buscando frame vacio...\n"; COM
        for (int i = 0; i < max_frames; ++i) {
            if (frame_to_page[i] == -1) {
                frame_to_use = i;
                //std::cout << "  Frame vacio encontrado en ID: " << frame_to_use << ". No se ejecuta politica CLOCK.\n"; COM
                break; // Se encontró un frame vacío, salir del bucle
            }
        }
    }

    // Si no se encontró un frame vacío (porque el buffer está lleno), entonces ejecutar evictPage
    if (frame_to_use == -1) {
        //std::cout << "  Buffer lleno o no se encontro frame vacio. Iniciando politica CLOCK para desalojar...\n"; COM
        if (!PaginaReemplazo()) {
            std::cout << "  ERROR: No se pudo desalojar ninguna pagina para cargar la Pagina " << page_id << ". Buffer lleno o todas las paginas fijas/pineadas.\n";
            return false; // No se pudo hacer espacio
        }
        // Después de un desalojo exitoso, la manecilla (`clock_hand`) apunta al frame disponible.
        frame_to_use = clock_hand;
        clock_hand = (clock_hand + 1) % max_frames;
        
    }

    // 3. Cargar la página desde disco (simulado)
    //std::cout << "  Cargando pagina " << page_id << " desde el disco (simulado)...\n"; COM
    std::vector<char> loaded_data = bufferManager->cargarBloqueFisico(page_id); // Asume que BufferManager tiene este método

    if (loaded_data.empty()) {
        std::cerr << "  ERROR: No se pudieron cargar los datos de la pagina " << page_id << " desde el disco.\n";
        // Si la carga falla, asegurarse de que el frame recién liberado/encontrado quede vacío
        if (frame_to_page[frame_to_use] == page_id) { // Solo si fue asignado a esta page_id antes del fallo
             frame_to_page[frame_to_use] = -1;
        }
        return false;
    }

    // 4. Crear la nueva entrada en el buffer
    Bloque new_bloque(page_id, loaded_data); // Crear objeto Bloque
    bloques[page_id] = new_bloque;           // Almacenar el objeto Bloque

    BufferEntry new_entry;
    new_entry.frame_id = frame_to_use;
    new_entry.page_id = page_id;
    new_entry.operacion = operacion;
    if(new_entry.operacion==1){
        new_entry.dirty = 1;
    }else{
        new_entry.dirty = 0;
    }
    new_entry.pin_count = 1;
    new_entry.pin_fijo = pin_fijo;

    buffer_map[page_id] = new_entry;
    page_to_frame[page_id] = frame_to_use;
    frame_to_page[frame_to_use] = page_id;
    use_bit[frame_to_use] = true; // Se marca como usada (segunda oportunidad)
    operaciones[frame_to_use].push(operacion); // Añadir la operación

    //std::cout << "  Pagina " << page_id << " cargada en Frame ID " << frame_to_use << ". PinCount: " << new_entry.pin_count << ".\n"; COM
    //std::cout << "  Pagina " << page_id << " inicializada como limpia (dirty=0).\n"; COM
    // La manecilla del clock no avanza después de cargar, solo lo hace en evictPage.
    return true;
}

//liberado, pagians con estado write escribirlas sin necesidad de preguntar al usuario
void BufferPool::liberarPagina(int LBA) {
    if (buffer_map.count(LBA)) {
        BufferEntry& entry = buffer_map.at(LBA);
        if (entry.pin_count > 0) {
            entry.pin_count--;
            //std::cout << "Pagina " << LBA << " liberada. PinCount decrementado a " << entry.pin_count << ".\n";
            if (!operaciones[entry.frame_id].empty()) {
                if(operaciones[entry.frame_id].front()==1){
                    bufferManager->escribirBloque(LBA);
                    entry.dirty=0;
                    operaciones[entry.frame_id].pop();
                }else{
                    operaciones[entry.frame_id].pop();
                }

                if(operaciones[entry.frame_id].front()==1){
                    entry.dirty=1;
                }
                //std::cout << "  Una operacion pendiente de la Pagina " << LBA << " eliminada de la cola.\n";
            }
        } else {
            std::cout << "Pagina " << LBA << " ya tiene PinCount en 0. No se puede liberar mas.\n";
        }
    } else {
        std::cout << "Pagina " << LBA << " no se encuentra en el buffer.\n";
    }
}


// Libera una página decrementando su pin_count
/*
void BufferPool::liberarPagina(int LBA) {
    if (buffer_map.count(LBA)) {
        BufferEntry& entry = buffer_map.at(LBA);
        if (entry.pin_count > 0) {
            entry.pin_count--;
            std::cout << "Pagina " << LBA << " liberada. PinCount decrementado a " << entry.pin_count << ".\n";
            // Solo quitar una operación si hay alguna pendiente para este frame
            
            if (!operaciones[entry.frame_id].empty()) {
                if(operaciones[entry.frame_id].front()==1){
                    cout<<"Desea guardar: s/S";
                    char mmm;
                    cin>>mmm;
                    if(mmm=='s'||mmm=='S'){
                        bufferManager->escribirBloque(LBA);
                        entry.dirty=0;
                        cout<<"Guardado con exito"<<endl;
                    }
                    cout<<"No guardado"<<endl;
                    entry.dirty=0;
                    operaciones[entry.frame_id].pop();
                }else{
                    operaciones[entry.frame_id].pop();
                }

                if(operaciones[entry.frame_id].front()==1){
                    entry.dirty=1;
                }
                std::cout << "  Una operacion pendiente de la Pagina " << LBA << " eliminada de la cola.\n";
            }
        } else {
            std::cout << "Pagina " << LBA << " ya tiene PinCount en 0. No se puede liberar mas.\n";
        }
    } else {
        std::cout << "Pagina " << LBA << " no se encuentra en el buffer.\n";
    }
}*/

// Obtiene un puntero al objeto Bloque cargado
Bloque* BufferPool::getBloque(int page_id) {
    if (bloques.count(page_id)) {
        return &bloques.at(page_id);
    }
    return nullptr;
}

// Accesor para cargar y obtener bloque, llamado por BufferManager
Bloque* BufferPool::accederPagina(int LBA, int operacion, bool pin_fijo) {
    if (CargarPagina(LBA, operacion, pin_fijo)) {
        return getBloque(LBA);
    }
    return nullptr;
}

// Métodos para controlar el pinning
void BufferPool::setPinFijo(int page_id, bool value) {
    if (buffer_map.count(page_id)) {
        buffer_map.at(page_id).pin_fijo = value;
        std::cout << "Pagina " << page_id << (value ? " fijada." : " desfijada.") << std::endl;
    } else {
        std::cout << "Pagina " << page_id << " no se encuentra en el buffer." << std::endl;
    }
}

void BufferPool::imprimirBuffer() const {
    // ... (rest of your existing print statements)
    std::cout << "Manecilla del Clock en Frame ID: " << clock_hand << "\n"; // Resaltar la manecilla
    std::cout << "Frame ID\tPage ID\tOperacion\tDirty\tPin Count\tPin Fijo\tUse Bit\tOperaciones \n";
    std::cout << "------------------------------------------------------------------------------------------------------------------------\n";

    for (int i = 0; i < max_frames; ++i) {
        int pid = frame_to_page[i];
        if (pid != -1) {
            const BufferEntry& e = buffer_map.at(pid);

            // Determine the operation to display
            std::string current_operation_display;
            if (!operaciones[i].empty()) {
                current_operation_display = operacionToString(operaciones[i].front()); // <--- CHANGE IS HERE: Use the front of the queue
            } else {
                current_operation_display = "N/A"; // Or "Empty" or whatever makes sense
            }

            std::cout << std::left << std::setw(8) << e.frame_id << "\t"
                      << std::left << std::setw(7) << e.page_id << "\t"
                      << std::left << std::setw(9) << current_operation_display << "\t" // Use the new string
                      << std::left << std::setw(5) << (e.dirty ? "Si" : "No") << "\t"
                      << std::left << std::setw(9) << e.pin_count << "\t"
                      << std::left << std::setw(8) << (e.pin_fijo ? "Si" : "No") << "\t"
                      << std::left << std::setw(7) << (use_bit[i] ? "1" : "0") << "\t";

            // Show pending operations (your existing logic for this is fine)
            std::queue<int> temp_queue = operaciones[i];
            bool first_op = true;
            while (!temp_queue.empty()) {
                if (!first_op) {
                    std::cout << ", ";
                }
                std::cout << operacionToString(temp_queue.front());
                temp_queue.pop();
                first_op = false;
            }
            std::cout << "\n";
        } else {
            std::cout << std::left << std::setw(8) << i << "\t<vacio>\t\t\t\t\t\t\t\t\n";
        }
    }
    std::cout << "------------------------------------------------------------------------------------------------------------------------\n";
}
// Imprime el contenido detallado de una página (Bloque)
void BufferPool::imprimirPagina(int page_id) {
    if (buffer_map.count(page_id) && bloques.count(page_id)) {
        const BufferEntry& entry = buffer_map.at(page_id);
        const Bloque& bloque = bloques.at(page_id); // Acceso a Bloque con at()

        std::cout << "\n== Contenido de la Pagina " << page_id << " ==\n";
        std::cout << "Frame ID: " << entry.frame_id << std::endl;
        std::cout << "Page ID: " << entry.page_id << std::endl;
        std::cout << "Operacion (al cargar): " << operacionToString(entry.operacion) << std::endl;
        std::cout << "Dirty: " << (entry.dirty ? "Si" : "No") << std::endl;
        std::cout << "Pin Count: " << entry.pin_count << std::endl;
        std::cout << "Pin Fijo: " << (entry.pin_fijo ? "Si" : "No") << std::endl;
        std::cout << "Use Bit: " << (use_bit[entry.frame_id] ? "1" : "0") << std::endl;

        std::cout << "Datos del Bloque (ej. primeros 50 chars): ";
        for (size_t i = 0; i < std::min((size_t)50, bloque.datos.size()); ++i) {
            std::cout << bloque.datos[i];
        }
        if (bloque.datos.size() > 50) {
            std::cout << "...";
        }
        std::cout << "\n\n";
    } else {
        std::cout << "Pagina " << page_id << " no se encuentra en el buffer." << std::endl;
    }
}

// Imprime el hit rate
void BufferPool::imprimirHit() const {
    std::cout << "\n== Hit Rate ==\n";
    std::cout << "Hits: " << hits << " / " << total_requests << " = "
              << (total_requests == 0 ? 0.0 : (double)hits / total_requests * 100.0) << "%\n";
}

// Imprime las operaciones pendientes por frame
void BufferPool::imprimirOperaciones() const {
    std::cout << "\n== Operaciones Pendientes por Frame ==\n";
    bool any_pending = false;
    for (int i = 0; i < max_frames; ++i) {
        if (!operaciones[i].empty()) {
            any_pending = true;
            std::cout << "Frame " << i << ": ";
            std::queue<int> temp_queue = operaciones[i]; // Copiar la cola para no modificar
            while (!temp_queue.empty()) {
                std::cout << operacionToString(temp_queue.front()) << " ";
                temp_queue.pop();
            }
            std::cout << std::endl;
        }
    }
    if (!any_pending) {
        std::cout << "No hay operaciones pendientes." << std::endl;
    }
}