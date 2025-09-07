#include <iostream>
#include "DISCO.h"
#include "MicroControlador.h"
#include "BufferManager.h"
#include "Bloque.h"
#include "SistemaGestor.h"
using namespace std;
Disco disco;

int main() {
    int opc = 0;
    bool ejecutando = true;

    cout << "Bienvenido al sistema de gestion de discos\n";
    cout << "1) Crear disco\n";
    cout << "2) Continuar en disco\n";
    cout << "Seleccione una opcion: ";
    cin >> opc;

    switch(opc) {
        case 1:
            disco.borrarDisco();
            disco.pedirDatos();
            disco.crearDisco();
            break;
        case 2:
            disco.recuperarDatosDisco();
            break;
        default:
            cout << "Opcion invalida. Saliendo.\n";
            return 1;
    }
    MicroControlador microControlador = MicroControlador(&disco);
    BufferManager buffer = BufferManager(&disco, &microControlador);
    SistemaGestor koichiBD = SistemaGestor(&buffer);
    if (opc == 2) { // Solo si estamos continuando en un disco existente
        koichiBD.reconstruirTodosLosIndices();
        koichiBD.imprimirNombresIndicesHash();
    }
    ejecutando = true;
    while (ejecutando) {
        cout << "\n1) Mostrar informacion del disco\n";
        cout << "2) Salir\n";
        cout << "3) Mostrar arbol del disco\n";
        cout << "4) Insertar esquema\n";
        cout << "5) Insertar datos\n";
        cout << "6) Borrar registro\n";
        cout << "7) SELECT de algun esquema\n";
        cout << "8) SELECT con condiciones\n";
        cout << "9) CLOCK SIMULADOR\n";
        cout << "10) Imprimir estado del bufferpool\n";
        cout << "11) Descontar por ISBN\n";
        cout << "12) Modificar precio/stock(valores int/float)\n";
        cout << "Seleccione una opcion: ";
        cin >> opc;
        switch (opc) {
            case 1:
                disco.mostrarInfo();
                break;
            case 2:
                ejecutando = false;
                break;
            case 3:
                disco.mostrarArbol("Disco");
                break;
            case 4:
                koichiBD.insertarEsquema();
                break;
            case 5:{
                cout<<"cuantos registros desea insertar? (ingrese 0 para insertar todo el archivo): ";
                int n;
                cin>>n;
                koichiBD.insertarNRegistro(n);
                break;
            }
            case 6:{
                cout<<"Ingrese id del registro a eliminar: ";
                int n2;
                cin>>n2;
                cout<<"Ingrese nombre del esquema:";
                string nameEsquema;
                cin>>nameEsquema;
                koichiBD.eliminarRegistro(n2, nameEsquema);
                break;
            }
            case 7:{
                cout<<"SELECT * FROM ";
                cout<<"Ingrese nombre del esquema a consultar: ";
                string nameEsquema;
                cin>>nameEsquema;
                koichiBD.seleccionarRegistros(nameEsquema);
                break;
            }
            case 8: {
                cout << "SELECT * FROM ";
                cout << "Ingrese nombre del esquema a consultar: ";
                string nameEsquema;
                cin >> nameEsquema;
                cin.ignore(); // Limpiar el buffer de entrada

                cout << "Ingrese condiciones (campo operador valor) separadas por comas: ";
                string condicionesInput;
                getline(cin, condicionesInput);

                vector<Condicion> condiciones;
                stringstream ss(condicionesInput);
                string condStr;
                while (getline(ss, condStr, ',')) {
                    stringstream condStream(condStr);
                    string campo, operador, valor;
                    condStream >> campo >> operador;
                    getline(condStream, valor); // Esto permite valores con espacios
                    // Quitar espacios iniciales del valor
                    if (!valor.empty() && valor[0] == ' ') valor = valor.substr(1);
                    if (!campo.empty() && !operador.empty() && !valor.empty()) {
                        condiciones.push_back({campo, operador, valor});
                    }
                }

                // DEBUG: Mostrar condiciones leídas
                cout << "DEBUG: Condiciones ingresadas:" << endl;
                for (const auto& c : condiciones) {
                    cout << "  Campo: " << c.campo << ", Operador: " << c.operador << ", Valor: " << c.valor << endl;
                }

                koichiBD.seleccionarWhere(nameEsquema, condiciones);
                break;
            }
            case 9: {
                int opc2=0;
                while (opc2!=8) {
                    cout << "\n--- Simulador Buffer Pool (Algoritmo Clock) ---\n";
                    cout << "1) Acceder/Cargar Pagina (L/W/PinFijo)\n";
                    cout << "2) Imprimir Estado del Buffer\n";
                    cout << "3) Imprimir Tasa de Aciertos (Hit Rate)\n";
                    cout << "4) Imprimir Operaciones Pendientes\n";
                    cout << "5) Liberar Pagina\n";
                    cout << "6) Fijar/Desfijar Pagina\n";
                    cout << "7) Imprimir Contenido de Pagina\n";
                    cout << "8) Salir del simulador\n";
                    cout << "Seleccione una opcion: ";
                    cin >> opc2;

                    switch (opc2) {
                            case 1: { // Cargar Pagina
                            int lba;
                            int op_int; // Cambié el nombre a op_int para evitar confusión con el tipo booleano de pin_fijo
                            bool pin_fijo;

                            cout << "Ingrese LBA de la pagina a cargar: ";
                            cin >> lba;

                            cout << "Tipo de operacion (0=lectura, 1=escritura): ";
                            cin >> op_int;

                            cout << "Pin fijo (1=si, 0=no): ";
                            cin >> pin_fijo;

                            if (op_int != 0 && op_int != 1) {
                                cout << "Error: Tipo de operacion invalido. Debe ser 0 (lectura) o 1 (escritura)." << std::endl;
                                break; // Salir de este caso del switch
                            }

                            // Llamar a loadPage y verificar su valor de retorno
                            if (buffer.bufferPool->CargarPagina(lba, op_int, pin_fijo)) {
                                cout << "Pagina " << lba << " cargada/accedida exitosamente." << std::endl;
                            } else {
                                cout << "Fallo al cargar/acceder la pagina " << lba << ". (Buffer lleno, pagina fija, o error de disco)." << std::endl;
                            }
                            break;
                        }
                        case 2: // Imprimir Estado del Buffer
                            buffer.bufferPool->imprimirBuffer();
                            break;
                        case 3: // Imprimir Tasa de Aciertos (Hit Rate)
                            buffer.bufferPool->imprimirHit();
                            break;
                        case 4: // Imprimir Operaciones Pendientes
                            buffer.bufferPool->imprimirOperaciones();
                            break;
                        case 5: { // Liberar Pagina
                            int lba;
                            cout << "Ingrese LBA de la pagina a liberar: ";
                            cin >> lba;
                            cin.ignore(numeric_limits<streamsize>::max(), '\n');
                            buffer.bufferPool->liberarPagina(lba);
                            break;
                        }
                        case 6: { // Fijar/Desfijar Pagina
                            int lba;
                            int pin_val;
                            cout << "Ingrese LBA de la pagina a fijar/desfijar: ";
                            cin >> lba;
                            cout << "Fijar (1) o Desfijar (0)? ";
                            cin >> pin_val;
                            cin.ignore(numeric_limits<streamsize>::max(), '\n');
                            buffer.bufferPool->setPinFijo(lba, (pin_val == 1));
                            break;
                        }
                        case 7: { // Imprimir Contenido de Pagina
                            int lba;
                            cout << "Ingrese LBA de la pagina a imprimir: ";
                            cin >> lba;
                            cin.ignore(numeric_limits<streamsize>::max(), '\n');
                            buffer.bufferPool->imprimirPagina(lba);
                            break;
                        }
                        case 8: // Salir del simulador
                            cout << "Saliendo del simulador de Buffer Pool.\n";
                            break;
                        default:
                            cout << "Opcion invalida. Intente de nuevo.\n";
                            break;
                    }
                }
                break;
            }
            case 10: { // Imprimir estado del bufferpool
                cout << "Estado del Buffer Pool:\n";
                buffer.bufferPool->imprimirBuffer();
                break;
            }
            case 11: { // Decrementar Stock
                string isbn_a_buscar;
                cout << "Ingrese el ISBN del libro para decrementar el stock: ";
                cin >> isbn_a_buscar;
                // Asumimos que el esquema es "books" y el campo de stock es "Cantidad"
                koichiBD.decrementarStockPorISBN(isbn_a_buscar, "books", "Cantidad");
                break;
            }
            case 12: { // Modificar un registro
                cout << "Ingrese consulta (ej: UPDATE books SET Precio = 99.99 WHERE ISBN = 978-0345391803):" << endl;
                string token, tabla, campo_set, nuevo_valor, campo_where, isbn;
                cout<< "UPDATE:";cin>>tabla;
                cout<< "SET:";cin>>campo_set;
                cout<< "Valor nuevo:";cin>>nuevo_valor;
                cout<< "WHERE ISBN:";cin>>isbn;

                if (!tabla.empty() && !campo_set.empty() && !nuevo_valor.empty()&& !isbn.empty()) {
                    koichiBD.modificarValorPorISBN(isbn, tabla, campo_set, nuevo_valor);
                } else {
                    cout << "Error: Consulta mal formada. Use el formato: UPDATE tabla SET campo = valor WHERE ISBN = valor_isbn" << endl;
                }
                break;
            }
            default:
                cout << "Opcion invalida.\n";
        }
    }
    return 0;
}

//g++ main.cpp Microcontrolador.cpp Disco.cpp BufferManager.cpp BufferPool.cpp Bloque.cpp HashExtendido.cpp SistemaGestor.cpp -o main

//g++ main3.cpp Microcontrolador.cpp Disco.cpp BufferManager.cpp BufferPool.cpp Bloque.cpp SistemaGestor.cpp -o main3