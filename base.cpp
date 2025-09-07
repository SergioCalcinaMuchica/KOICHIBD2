#include <iostream>
#include <vector>
#include "Btree.h" // Asegúrate de que este es el Btree.h final y corregido

// Main function to test the new B+ Tree implementation
int main()
{
    BPlusTree<int> tree(4); // Grado 4

    // --- Insertar elementos con su puntero de datos (LBA, offset) ---
    std::cout << "Insertando elementos..." << std::endl;
    std::vector<int> elements = {20, 7, 17, 25, 31, 1, 4, 10, 19, 21, 28, 42};
    for (int key : elements) {
        // Para la prueba, usamos un LBA y offset de ejemplo.
        // Por ejemplo, LBA = clave y Offset = clave * 10.
        std::pair<int, int> dummy_pointer = {key, key * 10};
        tree.insert(key, dummy_pointer);
        std::cout << "Insertado: " << key << std::endl;
    }
    
    std::cout << "\n--- Arbol B+ despues de las inserciones ---" << std::endl;
    tree.printLevelOrder();

    // --- Probar la función search ---
    std::cout << "\n--- Probando la busqueda (search) ---" << std::endl;
    int search_key = 17;
    auto result = tree.search(search_key);

    if (result) {
        // Si 'result' tiene un valor, accedemos a él con -> o con *
        std::cout << "Clave " << search_key << " encontrada! -> LBA: " << result->first << ", Offset: " << result->second << std::endl;
    } else {
        std::cout << "Clave " << search_key << " NO encontrada." << std::endl;
    }

    search_key = 99; // Una clave que no existe
    result = tree.search(search_key);
     if (result) {
        std::cout << "Clave " << search_key << " encontrada! -> LBA: " << result->first << ", Offset: " << result->second << std::endl;
    } else {
        std::cout << "Clave " << search_key << " NO encontrada." << std::endl;
    }


    // --- Probar la función de borrado ---
    std::cout << "\n--- Probando el borrado (remove) ---" << std::endl;
    tree.remove(20);
    std::cout << "Borrado: 20" << std::endl;
    tree.remove(21);
    std::cout << "Borrado: 21" << std::endl;
    tree.remove(31);
    std::cout << "Borrado: 31" << std::endl;
    
    std::cout << "\n--- Arbol B+ despues de los borrados ---" << std::endl;
    tree.printLevelOrder();

    // Opcional: Generar un archivo para visualizar el árbol
     tree.generateDotFile("bplus_tree_final.dot");

    return 0;
}