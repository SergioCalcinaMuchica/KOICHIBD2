#include "SistemaGestor.h"
#include <algorithm>
#include <string>
#include <vector>
#include <iomanip>
#include <cfloat>
SistemaGestor::SistemaGestor(BufferManager* bf){
    buffer=bf;
    tamSector = buffer->tamSector;
    sectoresPorBloque = buffer->sectoresPorBloque;
}

bool SistemaGestor::obtenerDatosEsquema(const string& nombreEsquema,vector<string>& atributos,vector<string>& tipos,vector<int>& bytesMax,int& tamRegistroTotal,int& LBAesquema,int& indiceBaseRegistros) {
    if (!verificarEsquemaExiste(nombreEsquema, &LBAesquema)) {
        cout << "ESQUEMA '" << nombreEsquema << "' NO EXISTE, ERROR" << endl;
        return false;
    }

    Bloque* busq = buffer->obtenerBloque(LBAesquema, 'L', 0);
    if (busq == nullptr) {
        cout << "ERROR: No se pudo obtener el bloque LBA " << LBAesquema << endl;
        return false;
    }

    int i = 0;
    while (busq->datos[i] != '\n') i++;
    i++; // Fin del nombre del esquema

    while (busq->datos[i] != '#') i++;
    i++; // Llega al tipo f/v

    char tipodeRegistro = busq->datos[i];
    i += 2; // Saltamos tipo y '#'

    tamRegistroTotal = 1; // Por el '\n'

    string aux_str = "";
    if (tipodeRegistro == 'f') {
        while (busq->datos[i] != '\n') {
            aux_str = "";
            while (busq->datos[i] != '#') aux_str += busq->datos[i++];
            atributos.push_back(aux_str);
            i++;

            aux_str = "";
            while (busq->datos[i] != '#') aux_str += busq->datos[i++];
            tipos.push_back(aux_str);
            i++;

            aux_str = "";
            while (busq->datos[i] != '#' && busq->datos[i] != '\n') aux_str += busq->datos[i++];
            int tam = stoi(aux_str);
            bytesMax.push_back(tam);
            tamRegistroTotal += tam;

            if (busq->datos[i] == '#') i++;
        }
    } else {
        cout << "ESQUEMA VARIABLE NO IMPLEMENTADO AUN." << endl;
        buffer->bufferPool->liberarPagina(LBAesquema);
        return false;
    }

    i++; // Saltamos '\n'
    while (busq->datos[i] != '@') i++;
    i++; // Saltamos '@'
    indiceBaseRegistros = i;

    buffer->bufferPool->liberarPagina(LBAesquema);
    return true;
}


vector<string> SistemaGestor::parseCSVLine(string& linea) {
    vector<string> resultado;
    string campo;
    bool dentroComillas = false;

    for (size_t i = 0; i < linea.size(); ++i) {
        char c = linea[i];
        if (c == '"') {
            dentroComillas = !dentroComillas; // Entrar/salir de comillas
        } else if (c == ',' && !dentroComillas) {
            resultado.push_back(campo);
            campo.clear();
        } else {
            campo += c;
        }
    }
    resultado.push_back(campo);
    return resultado;
}

int SistemaGestor::BloqueNDisponible(){ //devolvera el indice del siguiente bloque disponible y lo llenara con 1 indicando q esta ocupado
  int lba=0;
  bool encontrado=false;
  int indice=0; //posicion, LBA del bloque p
  int i=0;
  while(encontrado==false){
    i=0;
    Bloque* busq= buffer->obtenerBloque(0,'W', 0);
    while(busq->datos[i]!='\n') i++;
    i++;
    while(busq->datos[i]!='\n') i++;
    i++;
    while(busq->datos[i]!='0'){
      i++;
      indice++;
      if(i==busq->datos.size()){
        break; //se termino el bloque, hay que verificar si sigue el bitmap en otro bloque y si no es así entonces ya no hay bloques disponibles
      }
      if(busq->datos[i]=='0'){
        busq->datos[i]='1';
        buffer->bufferPool->liberarPagina(lba);
        return indice;
      }
    }
    if(busq->idsiguiente==0){
      cout<<"YA NO HAY BLOQUES DISPONIBLES";
      return 0; //indicador, 0 es si no hay bloques disponibles
    }
    buffer->bufferPool->liberarPagina(lba);
    lba=busq->idsiguiente;
  }
  cout<<"ERROR BLOQUENDISPONIBLE"<<endl;   
  return -1;
}

bool SistemaGestor::verificarEsquemaExiste(string nombreEsquema, int* LBAesquema){
    int lba=0;
    Bloque* busq= buffer->obtenerBloque(0,'L', 0); //LBA, L, pin empezamos buscando desde bloque 0 porq capaz esta ahí quien sabe :)
    int i=0;
    while(i<busq->datos.size()){
        if(busq->datos[i]==nombreEsquema[0]){
            for(int j=1;j<nombreEsquema.size();j++){
                i++;
                if(busq->datos[i]!=nombreEsquema[j]){
                    break;
                }
                if(busq->datos[i+1]=='#' && (j+1)==nombreEsquema.size()){
                    i++;i++;
                    string aux="";
                    while(busq->datos[i]!='\n'){
                        aux=aux+busq->datos[i];
                        i++;
                    }
                    *LBAesquema = stoi(aux);
                    buffer->bufferPool->liberarPagina(lba);
                    return true;
                }
            }
        }
        i++;
        if(i==busq->datos.size()){
            if(busq->idsiguiente==0){
                buffer->bufferPool->liberarPagina(lba);
                *LBAesquema = lba;
                return false;
            }else{
                buffer->bufferPool->liberarPagina(lba);
                lba=busq->idsiguiente;
                busq= buffer->obtenerBloque(lba,'L', 0);
                i=0;
            }
        }
    }
    buffer->bufferPool->liberarPagina(lba);
    *LBAesquema = lba;
    return false;
}

void SistemaGestor::insertarEsquema(){
    string nombreEsquema;
    char variableFijo;
    int contadorAtributos = 0;
    cout << "Ingrese el nombre del esquema: ";
    cin >> nombreEsquema;
    indices[nombreEsquema] = make_unique<ExtendibleHash>(); // se crea el hashing
    int lbaesquema;
    if(verificarEsquemaExiste(nombreEsquema, &lbaesquema)==true){
        cout<<"NOMBRE DE ESQUEMA YA EXISTE, ERROR"<<endl;
        cout<<lbaesquema;
        return;
    }
    cout<<"Fijo o variable? (f/v): ";
    cin>> variableFijo;
    cout<<"Cuantos atributos tendra el esquema?";
    cin>> contadorAtributos;
    string ingreso=nombreEsquema+"#"+variableFijo+"#"; //nombre del esquema + tipo de variable
    string aux;
    if(variableFijo=='f'){
        int contTAMregistro=0;
        for(int i=0;i<contadorAtributos;i++){ //int,float,varchar
            string nameAtributo;
            cout<<"Ingrese nombre del atributo:";
            cin>>nameAtributo;
            ingreso = ingreso + nameAtributo + "#";
            cout<<"Ingrese tipo del atributo:";
            cin>>aux;
            ingreso = ingreso + aux + "#";
            if(i<2){
                string hash_key = nombreEsquema + "." + nameAtributo;
                indices[hash_key] = make_unique<ExtendibleHash>(16);
            }
            /*
            if(aux=="float" && i!=0){
                btree_indices_float[nombreEsquema + "." + nameAtributo] = std::make_unique<BPlusTree<float>>(4); // Crear B+ Tree para el atributo
            }
            if(aux=="int" && i!=0){
                btree_indices_int[nombreEsquema + "." + nameAtributo] = std::make_unique<BPlusTree<int>>(4); // Crear B+ Tree para el atributo
            }*/
            cout<<"Ingrese cuantos caracteres(bytes) ocupa el atributo:"; //cantidad maxima de caracteres
            cin>>aux;
            ingreso = ingreso + aux + "#"; //fin de esquema
            contTAMregistro = contTAMregistro + stoi(aux); //sumamos el tamaño de los atributos
        }
        ingreso[ingreso.size()-1] = '\n'; //fin de esquema
        int indice = BloqueNDisponible();
        if(indice==0){
            cout<<"TODOS BLOQUES LLENOS, ERROR"<<endl;
            return;
        }else{
            string lineaMeta = nombreEsquema + "#" + to_string(indice) + "\n";
            
            int lba=0;
            Bloque* busq= buffer->obtenerBloque(lba,'L', 0);
            while(busq->idsiguiente!=0){ //VAMOS AL ID DEL ULTIMO BLOQUE DE LA METADATA por asi decirlo, donde deberiamos añadir el esquema
                buffer->bufferPool->liberarPagina(lba);
                lba=busq->idsiguiente;
                busq= buffer->obtenerBloque(lba,'L', 0);
            }
            if((busq->espacio_disponible-(lineaMeta.size()))<0){ //ns +1
                lba= busq->idsiguiente;
            }
            buffer->bufferPool->liberarPagina(lba);
            busq= buffer->obtenerBloque(lba,'W', 0);
            for(int i=0;i<lineaMeta.size();i++){
                busq->datos.push_back(lineaMeta[i]);
            }

            busq->putEspacio_disponible(busq->espacio_disponible-(lineaMeta.size()));
            buffer->bufferPool->liberarPagina(lba);
            lba=indice;
            Bloque* busq2= buffer->obtenerBloque(lba,'W', 0);
            for(int i=0;i<ingreso.size();i++){
                busq2->datos.push_back(ingreso[i]);
            }
            busq2->putEspacio_disponible(busq2->espacio_disponible-(ingreso.size()));
            buffer->bufferPool->liberarPagina(lba);

            //BITMAP
            contTAMregistro++; //para añadir /n para que se vea ordenado los registros
            Bloque* busq3= buffer->obtenerBloque(lba,'W', 0);
            int cantRegistros = busq3->espacio_disponible/contTAMregistro; //capacidad de registros por bloque
            cantRegistros = (busq3->espacio_disponible-cantRegistros-1)/contTAMregistro; //capacidad de registros por bloque, -1 por el @
            for(int i=0;i<cantRegistros;i++){
                busq3->datos.push_back('0'); //inicializamos el bitmap con 0s
            }
            busq3->datos.push_back('@');
            busq3->putEspacio_disponible(busq3->espacio_disponible-cantRegistros-1);
            
            buffer->bufferPool->liberarPagina(lba);
            
            return;
        }
        return;
    }else{
        //logica para variable, aun no implementada
        return;
    }
    return;
}

void SistemaGestor::insertarNRegistro(int n){ //cantidad de registros a insertar, nombre del archivo y nombre del esquema
    int CantdadRegistros = n; //cantidad de registros a insertar
    if(CantdadRegistros==0){
        CantdadRegistros=-1;
    }
    //Si n vale cero es que se insertara todo el archivo
    string nombreArchivo; //titanic.csv
    string nombreEsquema; //nombre del esquema
    cout<<"Ingrese nombre del archivo de donde importar archivos: ";
    cin>>nombreArchivo;
    cout<<"Ingrese nombre del esquema: ";
    cin>>nombreEsquema;
    int LBAesquema;
    if(verificarEsquemaExiste(nombreEsquema, &LBAesquema)==false){
        cout<<"ESQUEMA NO EXISTE, ERROR"<<endl;
        return;
    }
    Bloque* busq= buffer->obtenerBloque(LBAesquema,'W', 0);
    //-----------------------CONSEGUIMOS DATOS DEL ESQUEMA-----------------------
    char tipodeRegistro;
    int tamRegistroTotal=1; //tamaño total del registro
    vector<string> atributos; //nombre de los atributos
    vector<string> tipos; //tipo de los atributos 
    vector<int> bytesMax; //bytes maximos que ocupa cada atributo
    int i=0; //puntero para recorrer el bloque
    while(busq->datos[i]!='\n'){ //buscamos el nombre del esquema
        i++;
    }
    i++;
    while(busq->datos[i]!='#'){ //llegamos al f o v
        i++;
    }
    i++;
    tipodeRegistro = busq->datos[i]; //f o v
    i=i+2;
    string aux="";
    if(tipodeRegistro=='f'){ //si ingresaremos tamaño fijo
        while(busq->datos[i]!='\n'){ //mientras no lleguemos al final del esquema
            while(busq->datos[i]!='#'){ //nombre del atributo
                aux=aux+busq->datos[i];
                i++;
            }
            atributos.push_back(aux); 
            aux=""; //reiniciamos aux
            i++; //saltamos el #
            while(busq->datos[i]!='#'){ //tipo del atributo
                aux=aux+busq->datos[i];
                i++;
            }
            tipos.push_back(aux);
            i++; //saltamos el #
            aux="";
            while(busq->datos[i]!='#' &&busq->datos[i]!='\n'){ //bytes maximos que ocupa el atributo
                aux=aux+busq->datos[i];
                i++;
            }
            bytesMax.push_back(stoi(aux));
            aux="";
            if(busq->datos[i]=='#'){
                i++; //saltamos el #
            }
        }
    //---------------------------------------------------------------------------
        i++; //saltamos el \n y llegamos al bitmap
        int indiceBitmap=i; //puntero para recorrer el bitmap

        while(busq->datos[i]!='@'){
            i++;
        } //posicion donde esta @ ahora es como el cero
        i++; //saltamos el @ y llegamos al final de las cabeceras, ahora tiene que empezar los registros
        int indicebase=i;
        for(int k=0;k<atributos.size();k++){
            tamRegistroTotal = tamRegistroTotal + bytesMax[k]; //sumamos el tamaño de los atributos
        }
        bool TrabajoTerminado = false; //para saber si hemos terminado añadir los n registros;
        string linea;
        ifstream archivo(nombreArchivo); //abrimos el archivo
        getline(archivo,linea); //saltamos la primera linea porque ya hemos llenado con esquema (cabecera)
        int indiceLogicBitmap=0;
        while(getline(archivo,linea) && TrabajoTerminado==false){ //mientras no lleguemos al final del archivo y no hayamos terminado de insertar los registros
            CantdadRegistros--;
            vector<string> campos = parseCSVLine(linea);
            bool insertado = false;
            while(insertado==false){
                if(busq->datos[indiceBitmap]=='@'){ //significa que el bloque esta lleno y no hay espacio para mas registros
                    //hay que buscar otro bloque, actualizar el "bloque siguiente", actualizar espacio,reiniciar el indice, crear bitmap en el nuevo bloque
                    int lbasiguiente=busq->idsiguiente; //LBA del siguiente bloque
                    if(lbasiguiente==0){ //no hay siguiente bloque, hay que crear
                        int indice = BloqueNDisponible(); //conseguimos un bloque disponible
                        if(indice==0){ //no hay bloques disponibles
                            cout<<"NO HAY BLOQUES DISPONIBLES, ERROR"<<endl;
                            buffer->bufferPool->liberarPagina(LBAesquema);
                            return;
                        }
                        busq->putIdSiguiente(indice); //actualizamos el id del siguiente bloque
                        busq->putDisponible(1); //actualizamos la disponibilidad del bloque
                        buffer->bufferPool->liberarPagina(LBAesquema);
                        LBAesquema=indice; //actualizamos el LBA del esquema
                        busq=buffer->obtenerBloque(LBAesquema,'W', 0); //obtenemos el nuevo bloque
                        //creacion de bitmap en el nuevo bloque
                        int contTAMregistro=1; //para añadir /n para que se vea ordenado los registros
                        for(int k=0;k<atributos.size();k++){
                            contTAMregistro = contTAMregistro + bytesMax[k]; //sumamos el tamaño de los atributos
                        }
                        int cantRegistros = busq->espacio_disponible/contTAMregistro; //capacidad de registros por bloque
                        cantRegistros = (busq->espacio_disponible-cantRegistros-1)/contTAMregistro; //capacidad de registros por bloque, -1 por el @
                        indiceBitmap=busq->datos.size(); //reiniciamos el indice del bitmap
                        indiceLogicBitmap=0; //reiniciamos el indice logico del bitmap
                        for(int i=0;i<cantRegistros;i++){
                            busq->datos.push_back('0'); //inicializamos el bitmap con 0s
                        }
                        busq->datos.push_back('@');
                        indicebase=busq->datos.size();
                        busq->putEspacio_disponible(busq->espacio_disponible-cantRegistros-1); 
                    }else{ //hay siguiente bloque
                        cout<<"HUBO SGTE BLOQUE"<<endl;
                        buffer->bufferPool->liberarPagina(LBAesquema);
                        LBAesquema=lbasiguiente; //actualizamos el LBA del esquema
                        busq=buffer->obtenerBloque(LBAesquema,'W', 0); //obtenemos el nuevo bloque
                        int iaux=0;
                        while(busq->datos[iaux]!='\n'){ //buscamos el final de la cabecera del bloque
                            iaux++;
                        }
                        iaux++;
                        indiceBitmap=iaux;
                        while(busq->datos[iaux]!='@'){ //buscamos el @
                            iaux++;
                        }
                        indicebase=iaux+1; //posicion donde empieza el bitmap
                        indiceLogicBitmap=0; //reiniciamos el indice logico del bitmap
                    }
                }

                if(busq->datos[indiceBitmap]=='0'){ //encontramos espacio para un registro disponible, usarlo y actualizar bitmap
                    busq->datos[indiceBitmap]='1'; //actualizamos el bitmap
                    int ind_auxi=indicebase+(tamRegistroTotal*indiceLogicBitmap); //posicion donde se guardara el registro
                    int indLeyenda=ind_auxi; //para saber donde empieza el registro que servira para guardarlo en el offset del B+
                    cout<<busq->datos.size()<<endl;
                    if(ind_auxi>(busq->datos.size()-1)){ //se añade mediante push_back
                        for(int m=0;m<atributos.size();m++){
                            int auxiespacios=0;
                            for(int j=0;j<campos[m].size();j++){
                                busq->datos.push_back(campos[m][j]); //añadimos el campo al registro
                                cout<<campos[m][j];
                            }
                            auxiespacios=bytesMax[m]-campos[m].size(); //espacios que faltan para completar el campo
                            for(int j=0;j<auxiespacios;j++){
                                busq->datos.push_back(' '); //rellenamos con espacios
                                cout<<' ';
                            }
                        }
                        std::pair<int, int> rp = {LBAesquema, indLeyenda}; // Crear un puntero para el B+ Tree
                        //indices[nombreEsquema+"."+atributos[0]]->insert(stoi(campos[0]), LBAesquema);
                        //indices[nombreEsquema+"."+atributos[1]]->insert(stoi(campos[1]), LBAesquema);
                        for (int i = 0; i < atributos.size(); i++) {
                            string hash_key = nombreEsquema + "." + atributos[i];

                            // Busca si existe un índice para este atributo
                            auto it = indices.find(hash_key);

                            // Si el índice existe y el campo no está vacío...
                            if (it != indices.end() && !campos[i].empty()) {
                                string valor_a_indexar = campos[i];
                                
                                // ...insertar el valor (como string) y el LBA
                                it->second->insert(valor_a_indexar, rp); 
                                cout << "-> Indexado en '" << hash_key << "'." << endl;
                            }
                        }

                        busq->datos.push_back('\n'); //separador de registros
                        insertado = true; //registro insertado
                        busq->putEspacio_disponible(busq->espacio_disponible-tamRegistroTotal);
                    }else{//no se añade mediante push_back, se añade directamente en la posicion
                        int offset2 = ind_auxi;
                        for(int m=0;m<atributos.size();m++){
                            int auxiespacios=0;
                            for(int j=0;j<campos[m].size();j++){
                                busq->datos[ind_auxi]=campos[m][j]; //añadimos el campo al registro
                                ind_auxi++;
                            }
                            auxiespacios=bytesMax[m]-campos[m].size(); //espacios que faltan para completar el campo
                            for(int j=0;j<auxiespacios;j++){
                                busq->datos[ind_auxi]=' '; //rellenamos con espacios
                                ind_auxi++;
                            }
                        }
                        
                        std::pair<int, int> rp = {LBAesquema, offset2}; // Crear un puntero para el B+ Tree
                        //indices[nombreEsquema+"."+atributos[0]]->insert(stoi(campos[0]), LBAesquema);
                        //indices[nombreEsquema+"."+atributos[1]]->insert(stoi(campos[1]), LBAesquema);
                        for (int i = 0; i < atributos.size(); i++) {
                            string hash_key = nombreEsquema + "." + atributos[i];

                            // Busca si existe un índice para este atributo
                            auto it = indices.find(hash_key);

                            // Si el índice existe y el campo no está vacío...
                            if (it != indices.end() && !campos[i].empty()) {
                                string valor_a_indexar = campos[i];
                                
                                // ...insertar el valor (como string) y el LBA
                                it->second->insert(valor_a_indexar, rp); 
                                cout << "-> Indexado en '" << hash_key << "'." << endl;
                            }
                        }
                        

                        busq->datos[ind_auxi]='\n'; //separador de registros
                        insertado = true;
                    }
                    break;
                }
                indiceBitmap++;    
                indiceLogicBitmap++;
            }
            if(CantdadRegistros==0){ //si hemos insertado n registros, salimos del bucle
                TrabajoTerminado=true;
            }
        }
        //actualizar espacio del bloque

        for(int k=0;k<busq->datos.size();k++){
            cout<<busq->datos[k];
        }
        //buffer->liberarBloque(LBAesquema,true); //liberamos el bloque y lo escribimos
        buffer->bufferPool->liberarPagina(LBAesquema);
        
        return;
    }else{ //variable
        //logica de variable aun no implementada
        cout<<"ESQUEMA VARIABLE NO IMPLEMENTADO AUN, ERROR"<<endl;
        buffer->bufferPool->liberarPagina(LBAesquema);
        return;
    }
    buffer->bufferPool->liberarPagina(LBAesquema);
    cout<<"ARCHIVO NO EXISTE, ERROR"<<endl;
    return;
}

void SistemaGestor::eliminarRegistro(int id, string nameEsquema) { // 'n' ahora es el ID del registro
    // ## PASO 1: Obtener los datos del esquema ##
    vector<string> atributosK;
    vector<int> bytesMaxK;
    int tamRegistroK;
    int LBAesquema; // LBA del primer bloque (no necesariamente donde está el registro)
    vector<string> tiposK;
    int baseDatosK;

    if (!obtenerDatosEsquema(nameEsquema, atributosK, tiposK, bytesMaxK, tamRegistroK, LBAesquema, baseDatosK)) {
        cout << "Error: No se pudo obtener la informacion del esquema '" << nameEsquema << "'." << endl;
        return;
    }

    // ## PASO 2: Usar el índice hash del ID para encontrar el registro ##
    string pk_name = atributosK[0]; // Asumimos que el ID es el primer atributo
    string hash_key = nameEsquema + "." + pk_name;
    auto it = indices.find(hash_key);

    if (it == indices.end()) {
        cout << "Error: No existe un indice para el ID. No se puede eliminar eficientemente." << endl;
        // Aquí podrías implementar una búsqueda secuencial como plan B si quisieras
        return;
    }

    string valor_buscado = to_string(id);
    auto resultado = it->second->find(valor_buscado);

    if (!resultado) {
        cout << "Error: No se encontró ningún registro con el ID " << id << "." << endl;
        return;
    }

    // ## PASO 3: Eliminar el registro usando el LBA y Offset encontrados ##
    pair<int, int> puntero = *resultado;
    int lba = puntero.first;
    int offset = puntero.second;

    Bloque* currentBlock = buffer->obtenerBloque(lba, 'W', 0);
    if (!currentBlock) {
        cout << "Error: No se pudo obtener el bloque LBA " << lba << " para eliminar." << endl;
        return;
    }

    // --- Lógica para actualizar TODOS los demás índices ---
    int offset_campo_actual = offset;
    for (int k = 0; k < atributosK.size(); ++k) {
        string secondary_hash_key = nameEsquema + "." + atributosK[k];
        auto secondary_it = indices.find(secondary_hash_key);

        if (secondary_it != indices.end()) {
            string valor_a_eliminar(currentBlock->datos.begin() + offset_campo_actual,
                                    currentBlock->datos.begin() + offset_campo_actual + bytesMaxK[k]);
            
            size_t last = valor_a_eliminar.find_last_not_of(" ");
            valor_a_eliminar = (last == string::npos) ? "" : valor_a_eliminar.substr(0, last + 1);

            if (!valor_a_eliminar.empty()) {
                secondary_it->second->remove(valor_a_eliminar);
                cout << "-> Entrada '" << valor_a_eliminar << "' eliminada del indice '" << secondary_hash_key << "'." << endl;
            }
        }
        offset_campo_actual += bytesMaxK[k];
    }

    // --- Lógica para actualizar el bitmap y los datos en el disco ---
    // Necesitamos calcular la posición del bitmap para este bloque específico
    int i = 0;
    while (i < currentBlock->datos.size() && currentBlock->datos[i] != '\n') i++; i++;
    if (lba == LBAesquema) { // El primer bloque tiene una línea extra para el esquema
         while (i < currentBlock->datos.size() && currentBlock->datos[i] != '\n') i++; i++;
    }
    int indiceBitmapStart = i;
    while (i < currentBlock->datos.size() && currentBlock->datos[i] != '@') i++; i++;
    int indiceBaseRegistros = i;

    // Calculamos el slot lógico a partir del offset
    int slot_logico = (offset - indiceBaseRegistros) / tamRegistroK;
    int indiceBitmapLocal = indiceBitmapStart + slot_logico;

    if (currentBlock->datos[indiceBitmapLocal] == '1') {
        currentBlock->datos[indiceBitmapLocal] = '0';
        fill(currentBlock->datos.begin() + offset, currentBlock->datos.begin() + offset + tamRegistroK, '-');
        currentBlock->putEspacio_disponible(currentBlock->espacio_disponible + tamRegistroK);
        cout << "Registro con ID " << id << " eliminado exitosamente." << endl;
    } else {
        // Esto podría pasar si los datos y el índice están desincronizados
        cout << "Error de consistencia: El indice apuntaba a un registro ya borrado." << endl;
    }

    buffer->bufferPool->liberarPagina(lba);
}

void SistemaGestor::seleccionarRegistros(string nombreEsquema) {
    // 1. Obtener el LBA inicial del esquema
    int LBAesquema;
    if (verificarEsquemaExiste(nombreEsquema, &LBAesquema) == false) {
        cout << "ESQUEMA '" << nombreEsquema << "' NO EXISTE, ERROR" << endl;
        return;
    }

    // Obtener el primer bloque del esquema en modo lectura (L)
    Bloque* busq = buffer->obtenerBloque(LBAesquema, 'L', 0);
    if (busq == nullptr) {
        cout << "ERROR: No se pudo obtener el bloque LBA " << LBAesquema << endl;
        return;
    }

    // 2. CONSEGUIR DATOS DEL ESQUEMA (copiado de insertarNRegistro/eliminarRegistro)
    char tipodeRegistro;
    int tamRegistroTotal = 1; // tamaño total del registro (incluye el '\n' separador)
    vector<string> atributos; // nombre de los atributos
    vector<string> tipos;     // tipo de los atributos
    vector<int> bytesMax;     // bytes maximos que ocupa cada atributo

    int i = 0; // puntero para recorrer el bloque
    while(busq->datos[i] != '\n'){ // buscamos el final del nombre del esquema
        i++;
    }
    i++;
    while(busq->datos[i] != '#'){ // llegamos al f o v
        i++;
    }
    i++;
    tipodeRegistro = busq->datos[i]; // f o v
    i = i + 2; // Salta el tipo de registro y el siguiente '#'

    string aux_str = "";
    if(tipodeRegistro == 'f'){ // si es tamaño fijo
        while(busq->datos[i] != '\n'){ // mientras no lleguemos al final del esquema
            // Nombre del atributo
            aux_str = "";
            while(busq->datos[i] != '#'){
                aux_str += busq->datos[i];
                i++;
            }
            atributos.push_back(aux_str);
            i++; // salta el '#'

            // Tipo del atributo
            aux_str = "";
            while(busq->datos[i] != '#'){
                aux_str += busq->datos[i];
                i++;
            }
            tipos.push_back(aux_str);
            i++; // salta el '#'

            // Bytes máximos
            aux_str = "";
            while(busq->datos[i] != '#' && busq->datos[i] != '\n'){
                aux_str += busq->datos[i];
                i++;
            }
            bytesMax.push_back(stoi(aux_str));
            tamRegistroTotal += stoi(aux_str); // Sumamos al tamaño total del registro
            if(busq->datos[i] == '#'){ i++; } // Salta el '#' si existe
        }
    } else { // Si es variable
        cout << "SELECCIONAR REGISTROS: ESQUEMA VARIABLE NO IMPLEMENTADO AUN." << endl;
        buffer->bufferPool->liberarPagina(LBAesquema); // No se procesa, solo liberar
        return;
    }

    i++; // saltamos el '\n' y llegamos al inicio del bitmap
    int indiceBitmapStart = i; // Posición inicial del bitmap en el bloque
    while(busq->datos[i] != '@'){ // buscamos el '@' que marca el fin del bitmap
        i++;
    }
    i++; // saltamos el '@' y llegamos al inicio de los datos de registros
    int indiceBaseRegistros = i; // Posición donde empiezan los datos de los registros

    // 3. Imprimir cabecera de la tabla (nombres de atributos)
    int lineasdiv=0;
    for (size_t k = 0; k < atributos.size(); ++k) {
        cout << atributos[k];
        lineasdiv+= atributos[k].size();
        if(atributos[k].size() < bytesMax[k]){
            for(size_t k2 = atributos[k].size();k2<bytesMax[k];++k2){
                cout<<" ";
                lineasdiv++;
            }
        }
        if (k < atributos.size() - 1) {
            cout << "|";
            lineasdiv++;
        }
    }
    cout << endl;
    for(int m = 0; m < lineasdiv; ++m) {
        cout << "-"; // Imprimir guiones para separar la cabecera

    }
    cout << endl;

    // 4. Recorrer bloques y imprimir registros
    int currentLBA = LBAesquema;
    Bloque* currentBlock = busq; // El bloque actual es el que acabamos de obtener
    int iaux=0;
    while(currentBlock->datos[iaux] != '\n'){ iaux++; } // Saltar cabecera de del bloque
    iaux++; // Saltar '\n'
    while (currentBlock != nullptr) {
        // Recalcular indiceBitmapStart y indiceBaseRegistros para el bloque actual
        // (Aunque para el primer bloque ya están calculados, es buena práctica para la cadena)
        while(currentBlock->datos[iaux] != '\n'){ iaux++; } // Saltar cabecera de esquema
        iaux++; // Saltar '\n'
        int blockIndiceBitmapStart = iaux;
        while(currentBlock->datos[iaux] != '@'){ iaux++; } // Saltar bitmap
        iaux++; // Saltar '@'
        int blockIndiceBaseRegistros = iaux;

        // Calcular la cantidad de registros posibles en este bloque
        int bytesDespuesBitmap = currentBlock->datos.size() - blockIndiceBaseRegistros;
        int cantRegistrosEnEsteBloque = bytesDespuesBitmap / tamRegistroTotal;

        for (int j = 0; j < cantRegistrosEnEsteBloque; ++j) {
            int indiceBitmapLocal = blockIndiceBitmapStart + j;

            if (indiceBitmapLocal >= currentBlock->datos.size() || currentBlock->datos[indiceBitmapLocal] == '@') {
                // Si llegamos al final del bitmap o al '@' antes de la capacidad calculada, salimos.
                break;
            }
            
            if (currentBlock->datos[indiceBitmapLocal] == '1') { // Si el slot está ocupado
                int offsetRegistro = blockIndiceBaseRegistros + (j * tamRegistroTotal);

                // Asegurarse de que el offset no exceda el tamaño del vector de datos
                if (offsetRegistro + tamRegistroTotal > currentBlock->datos.size()) {
                    // Esto indica un problema, el registro se sale de los límites del bloque.
                    // Podría deberse a un tamRegistroTotal mal calculado o corrupción.
                    cerr << "Advertencia: Registro fuera de limites en LBA " << currentLBA << ", slot " << j << endl;
                    break; 
                }

                int currentRecordPos = offsetRegistro;
                for (size_t k = 0; k < atributos.size(); ++k) {
                    string valorCampo;
                    int bytesCampo = bytesMax[k];
                    
                    for (int m = 0; m < bytesCampo; ++m) {
                        if (currentRecordPos < currentBlock->datos.size() && currentBlock->datos[currentRecordPos] != '\n') {
                            valorCampo += currentBlock->datos[currentRecordPos];
                        } else {
                            break; // Se encontró el final del registro antes de lo esperado
                        }
                        currentRecordPos++;
                    }
                    
                    // Eliminar espacios al final
                    /*
                    size_t lastNonSpace = valorCampo.find_last_not_of(' ');
                    if (string::npos != lastNonSpace) {
                        valorCampo = valorCampo.substr(0, lastNonSpace + 1);
                    } else {
                        valorCampo = ""; // Si todo son espacios, que quede vacío
                    }*/

                    cout << valorCampo;
                    if (k < atributos.size() - 1) {
                        cout << "|";
                    }
                    
                }
                cout << endl; // Fin del registro
            }
        }

        // Moverse al siguiente bloque
        int nextLBA = currentBlock->idsiguiente;
        buffer->bufferPool->liberarPagina(currentLBA); // Liberar el bloque actual (solo lectura, no modificado)
        iaux = 0;
        if (nextLBA == 0) {
            break; // No hay más bloques en la cadena
        }

        currentLBA = nextLBA;
        currentBlock = buffer->obtenerBloque(currentLBA, 'L', 0); // Obtener el siguiente bloque en modo lectura
        if (currentBlock == nullptr) {
            cout << "ERROR: No se pudo obtener el siguiente bloque LBA " << currentLBA << endl;
            break; // Salir si no se puede obtener el bloque
        }
    }
    // El último bloque obtenido ya fue liberado dentro del bucle si nextLBA != 0,
    // o al principio si el esquema tenía un solo bloque y se procesó completamente.
    // No necesitamos una liberación final aquí.
}


void SistemaGestor::seleccionarWhere(string nombreEsquema, const vector<Condicion>& condiciones) {
    // 1. Obtener el LBA inicial del esquema
    int LBAesquema;
    if (verificarEsquemaExiste(nombreEsquema, &LBAesquema) == false) {
        cout << "ESQUEMA '" << nombreEsquema << "' NO EXISTE, ERROR" << endl;
        return;
    }

    vector<string> atributosK, tiposK;
    vector<int> bytesMaxK;
    int tamRegistroK, lbaK, baseDatosK;
    vector<int> lbas;
    if (!obtenerDatosEsquema(nombreEsquema, atributosK, tiposK, bytesMaxK, tamRegistroK, lbaK, baseDatosK)) {
        cout<<"No se pudo obtener los datos del esquema '" << nombreEsquema << "'." << endl;
        return;
    }

    lbas.clear();
    const Condicion& cond = condiciones[0];
    string hash_key = nombreEsquema + "." + cond.campo;
    auto it = indices.find(hash_key);

    if(it != indices.end()){ //HASHING
        cout<<"REALIZADO CON HASHING"<<endl;
        string valor_buscado = cond.valor;
        auto resultado = it->second->find(valor_buscado);

        if (resultado) {
            std::pair<int, int> puntero = *resultado;
            int lba = puntero.first;
            int offset = puntero.second;

            cout << "-> Acceso directo. Registro encontrado en LBA " << lba << ", Offset " << offset << "." << endl;

            // 3. ...ir DIRECTAMENTE al registro y mostrarlo (SIN búsqueda secuencial)
            Bloque* bloque = buffer->obtenerBloque(lba, 'L', 0);
            if (bloque) {
                int pos_actual = offset;
                // Itera por cada atributo para imprimir el registro completo
                for (size_t k = 0; k < atributosK.size(); ++k) {
                    // Extrae el valor del campo
                    string valorCampo(bloque->datos.begin() + pos_actual, bloque->datos.begin() + pos_actual + bytesMaxK[k]);
                    
                    // Limpia los espacios en blanco del final
                    size_t last = valorCampo.find_last_not_of(" ");
                    valorCampo = (last == string::npos) ? "" : valorCampo.substr(0, last + 1);
                    
                    cout << valorCampo;
                    if (k < atributosK.size() - 1) {
                        cout << " | ";
                    }
                    pos_actual += bytesMaxK[k]; // Mueve la posición al siguiente campo
                }
                cout << endl;
                buffer->bufferPool->liberarPagina(lba);
            }
        } else {
            cout << "Valor '" << valor_buscado << "' no encontrado en el indice." << endl;
        }

        return;

        /*
        for(int i=0;i<lbas.size();i++){
            cout<<"INCIANDO"<<lbas[i]<<endl;
            Bloque* busq = buffer->obtenerBloque(lbas[i], 'L', 0);
            int lba_liberar=lbas[i];
            int m=0;
            int cursor=0;
            while (cursor < busq->datos.size() && busq->datos[cursor] != '@') {
                cursor++;
            }
            cursor++;
            int empiezo=cursor;
            bool encontrado = false;
            while(!encontrado){
                string aux="";
                for(int j=0;j<bytesMaxK[0];j++){
                    aux=aux+busq->datos[empiezo+j];
                }
                aux.erase(aux.find_last_not_of(" \t\n\r\f\v") + 1);
                if(aux==condiciones[0].valor){
                    encontrado = true;
                    cout << "Registro encontrado en LBA: " << lbas[i] << endl;
                    // Imprimir el registro completo
                    int currentRecordPos = empiezo;
                    for (size_t k = 0; k < atributosK.size(); ++k) {
                        string valorCampo;
                        for (int m = 0; m < bytesMaxK[k]; ++m) {
                            if (currentRecordPos < busq->datos.size()) {
                                valorCampo += busq->datos[currentRecordPos];
                                currentRecordPos++;
                            }
                        }
                        // Eliminar espacios al final
                        size_t lastNonSpace = valorCampo.find_last_not_of(' ');
                        if (lastNonSpace != string::npos) {
                            valorCampo = valorCampo.substr(0, lastNonSpace + 1);
                        } else {
                            valorCampo = "";
                        }
                        cout << valorCampo;
                        if (k < atributosK.size() - 1) {
                            cout << " | ";
                        }
                    }
                    cout << endl; // Fin del registro
                }
                empiezo += tamRegistroK; // Avanzar al siguiente registro
                if (empiezo >= busq->datos.size() || busq->datos[empiezo] == '@') {
                    // Si llegamos al final del bloque o al final del bitmap, salimos
                    cout << "No se encontraron más registros en LBA: " << lbas[i] << endl;
                    break;
                }
            }
            buffer->bufferPool->liberarPagina(lba_liberar); // Liberar el bloque después de procesarlo
        }
        return;
        */
    }

    /*
    // 1. Determinar el tipo del atributo en la condición
    for(size_t i=0; i < atributosK.size(); ++i) {
        if(atributosK[i] == cond.campo) {
            tipo_campo = tiposK[i];
            break;
        }
    }
    
    // Vector para guardar los punteros a los registros que cumplen la condición
    std::vector<std::pair<int, int>> resultados;

    // 2. Usar el índice B+ Tree apropiado (INT o FLOAT)
    if (tipo_campo == "int") {
        auto it = btree_indices_int.find(btree_map_key);
        if (it != btree_indices_int.end()) {
            cout << " Usando B+ Tree de enteros para '" << cond.campo << "'." << endl;
            auto& btree_ptr = it->second;
            int valor_cond = stoi(cond.valor);

            if (cond.operador == "=") {
                auto resultado_opcional = btree_ptr->search(valor_cond);
                if (resultado_opcional) {
                    resultados.push_back(*resultado_opcional); // Añadir el único resultado
                }
            } else { // Es un operador de rango
                if (cond.operador == ">") resultados = btree_ptr->range_search(valor_cond + 1, INT_MAX);
                else if (cond.operador == ">=") resultados = btree_ptr->range_search(valor_cond, INT_MAX);
                else if (cond.operador == "<") resultados = btree_ptr->range_search(INT_MIN, valor_cond - 1);
                else if (cond.operador == "<=") resultados = btree_ptr->range_search(INT_MIN, valor_cond);
            }
        }
    } else if (tipo_campo == "float") {
        auto it = btree_indices_float.find(btree_map_key);
        if (it != btree_indices_float.end()) {
            cout << " Usando B+ Tree de flotantes para '" << cond.campo << "'." << endl;
            auto& btree_ptr = it->second;
            float valor_cond = stof(cond.valor);

            if (cond.operador == "=") {
                // Nota: La búsqueda de igualdad exacta en flotantes puede ser problemática.
                // Una búsqueda por rango pequeño sería más robusta, pero search() funciona para este caso.
                auto resultado_opcional = btree_ptr->search(valor_cond);
                if (resultado_opcional) {
                    resultados.push_back(*resultado_opcional);
                }
            } else { // Es un operador de rango
                if (cond.operador == ">") resultados = btree_ptr->range_search(valor_cond + 0.00001f, FLT_MAX);
                else if (cond.operador == ">=") resultados = btree_ptr->range_search(valor_cond, FLT_MAX);
                else if (cond.operador == "<") resultados = btree_ptr->range_search(FLT_MIN, valor_cond - 0.00001f);
                else if (cond.operador == "<=") resultados = btree_ptr->range_search(FLT_MIN, valor_cond);
            }
        }
    }

    // 3. Si se encontraron resultados con el índice, imprimirlos
    if (!resultados.empty()) {
        // Imprimir cabecera de la tabla
        for (const auto& attr : atributosK) cout << attr << " | ";
        cout << "\n------------------------------------------------\n";

        // Recorrer los punteros y mostrar cada registro
        for (const auto& puntero : resultados) {
            int lba = puntero.first;
            int offset = puntero.second;
            Bloque* bloque = buffer->obtenerBloque(lba, 'L', 0);

            if (bloque) {
                int pos_actual = offset;
                // Imprimir cada campo del registro
                for (size_t k = 0; k < atributosK.size(); ++k) {
                    string valorCampo(bloque->datos.begin() + pos_actual, bloque->datos.begin() + pos_actual + bytesMaxK[k]);
                    // Limpiar espacios en blanco del final
                    size_t last = valorCampo.find_last_not_of(" \t\n\r\f\v");
                    valorCampo = (last == string::npos) ? "" : valorCampo.substr(0, last + 1);
                    
                    cout << valorCampo << " | ";
                    pos_actual += bytesMaxK[k]; // Mover la posición al siguiente campo
                }
                cout << endl;
                buffer->bufferPool->liberarPagina(lba);
            }
        }
        return; // Terminar la función porque ya se usó el índice
    }*/
    // Obtener el primer bloque del esquema en modo lectura (L)
    cout<<"BUSQUEDA SECUENCIAL"<<endl;
    cout<<"LBA USADO EN BUSQUEDA SECUENCUAL:"<<LBAesquema<<endl;
    Bloque* busq = buffer->obtenerBloque(LBAesquema, 'L', 0);
    if (busq == nullptr) {
        cout << "ERROR: No se pudo obtener el bloque LBA " << LBAesquema << endl;
        return;
    }

    // 2. Parsear atributos y calcular tamaño de registro (igual que en seleccionarRegistros)
    char tipodeRegistro;
    int tamRegistroTotal = 1; // tamaño total del registro (incluye el '\n' separador)
    vector<Atributo> atributos;

    int i = 0;
    while(busq->datos[i] != '\n'){ i++; }
    i++;
    while(busq->datos[i] != '#'){ i++; }
    i++;
    tipodeRegistro = busq->datos[i];
    i = i + 2;

    string aux_str = "";
    if(tipodeRegistro == 'f'){
        while(busq->datos[i] != '\n'){
            // Nombre
            aux_str = "";
            while(busq->datos[i] != '#'){ aux_str += busq->datos[i]; i++; }
            Atributo attr;
            attr.nombre = aux_str;
            i++;
            // Tipo
            aux_str = "";
            while(busq->datos[i] != '#'){ aux_str += busq->datos[i]; i++; }
            attr.tipo = aux_str;
            i++;
            // Longitud
            aux_str = "";
            while(busq->datos[i] != '#' && busq->datos[i] != '\n'){ aux_str += busq->datos[i]; i++; }
            attr.longitud = stoi(aux_str);
            atributos.push_back(attr);
            tamRegistroTotal += attr.longitud;
            if(busq->datos[i] == '#'){ i++; }
        }
    }
    cout << "DEBUG: Atributos reconocidos para el esquema '" << nombreEsquema << "':" << endl;
    for (const auto& attr : atributos) {
        cout << "  Nombre: " << attr.nombre << ", Tipo: " << attr.tipo << ", Longitud: " << attr.longitud << endl;
    }
    cout << "DEBUG: Tamaño total de registro: " << tamRegistroTotal << endl;

    int currentLBA = LBAesquema;
    Bloque* currentBlock = busq;
    //Mostra cabecera de la tabla
    for (size_t k = 0; k < atributos.size(); ++k) {
        cout << atributos[k].nombre;
        if (k < atributos.size() - 1) {
            cout << " | ";
        }
    }
    cout << endl;
    for (size_t k = 0; k < atributos.size(); ++k) {
        for (int m = 0; m < atributos[k].nombre.length(); ++m) {
            cout << "-";
        }
        if (k < atributos.size() - 1)cout << "---";
    }   
    cout<<endl;
    int auxipro=0;
    while (currentBlock != nullptr) {
        // Recalcula los índices para el bloque actual
        int iaux = 0;
        while(currentBlock->datos[iaux] != '\n') iaux++; iaux++; // Saltar cabecera de bloque
        if(auxipro==0){
            while(currentBlock->datos[iaux] != '\n') iaux++; iaux++; // Saltar cabecera de esquema
            auxipro=1;
        }
        int blockIndiceBitmapStart = iaux;
        while(currentBlock->datos[iaux] != '@') iaux++; iaux++; // Saltar bitmap
        int blockIndiceBaseRegistros = iaux;

        int bytesDespuesBitmap = currentBlock->datos.size() - blockIndiceBaseRegistros;
        int cantRegistrosEnEsteBloque = bytesDespuesBitmap / tamRegistroTotal;

        for (int j = 0; j < cantRegistrosEnEsteBloque; ++j) {
            int indiceBitmapLocal = blockIndiceBitmapStart + j;
            if (currentBlock->datos[indiceBitmapLocal] == '1') {
                int offsetRegistro = blockIndiceBaseRegistros + (j * tamRegistroTotal);
                int currentRecordPos = offsetRegistro;
                vector<string> valoresCampoLeidos;
                // Leer todos los valores de los campos del registro
                for (const auto& attr : atributos) {
                    string valorCampo;
                    for (int m = 0; m < attr.longitud; ++m) {
                        if (currentRecordPos < currentBlock->datos.size()) {
                            valorCampo += currentBlock->datos[currentRecordPos];
                            currentRecordPos++;
                        }
                    }
                    // Quitar espacios a la derecha
                    size_t lastNonSpace = valorCampo.find_last_not_of(' ');
                    if (lastNonSpace != string::npos) {
                        valorCampo = valorCampo.substr(0, lastNonSpace + 1);
                    } else {
                        valorCampo = "";
                    }
                    valoresCampoLeidos.push_back(valorCampo);
                }
                // Evaluar las condiciones
                bool cumple = true;
                for (const auto& cond : condiciones) {
                    for (size_t k = 0; k < atributos.size(); ++k) {
                        if (atributos[k].nombre == cond.campo) {
                            string tipo = atributos[k].tipo;
                            string valRegistro = valoresCampoLeidos[k];
                            string valCondicion = cond.valor;

                            if (tipo == "int") {
                                if (valRegistro.empty() || valCondicion.empty()) {
                                    cumple = false;
                                } else if (!compare(stoi(valRegistro), stoi(valCondicion), cond.operador)) {
                                    cumple = false;
                                }
                            } else if (tipo == "float") {
                                if (valRegistro.empty() || valCondicion.empty()) {
                                    cumple = false;
                                } else if (!compare(stof(valRegistro), stof(valCondicion), cond.operador)) {
                                    cumple = false;
                                }
                            } else if (tipo == "string"){
                                if(!compare(valRegistro, valCondicion, cond.operador)){
                                    cumple=false;
                                }
                            }
                            break; // Campo encontrado, no seguir buscando
                        }
                    }
                    if (!cumple) break; // Ya falló alguna condición
                }
                if (cumple) {
                    // Imprimir el registro que cumple las condiciones
                    for (size_t k = 0; k < valoresCampoLeidos.size(); ++k) {
                        cout << valoresCampoLeidos[k];
                        if (k < valoresCampoLeidos.size() - 1)cout << " | ";
                    }
                    cout << endl; // Fin del registro
                }
            }
        }
        // Moverse al siguiente bloque
        int nextLBA = currentBlock->idsiguiente;
        buffer->bufferPool->liberarPagina(currentLBA);

        if (nextLBA == 0) break;
        currentLBA = nextLBA;
        currentBlock = buffer->obtenerBloque(currentLBA, 'L', 0);
    }
}

void SistemaGestor::reconstruirTodosLosIndices() {
    cout << "Iniciando reconstruccion de todos los indices..." << endl;
    
    // ## PASO 1: Encontrar todos los esquemas existentes leyendo la metadata (Bloque 0) ##
    vector<pair<string, int>> esquemas; // Guardará pares de {nombreEsquema, LBA}
    Bloque* metadata = buffer->obtenerBloque(0, 'L', 0);
    if (!metadata) {
        cout << "Error: No se pudo leer el bloque de metadata." << endl;
        return;
    }
    
    // Lógica para parsear la lista de esquemas del bloque 0
    int i = 0;
    while (i < metadata->datos.size() && metadata->datos[i] != '\n') i++; i++; // Saltar cabecera del bloque
    while (i < metadata->datos.size() && metadata->datos[i] != '\n') i++; i++; // Saltar datos del disco
    while (i < metadata->datos.size() && (metadata->datos[i] == '0' || metadata->datos[i] == '1')) i++; // Saltar bitmap de bloques

    while (i < metadata->datos.size()) {
        string nombre = "", lbaStr = "";
        while (i < metadata->datos.size() && metadata->datos[i] != '#' && metadata->datos[i] != '\n') nombre += metadata->datos[i++];
        if (i < metadata->datos.size() && metadata->datos[i] == '#') i++;
        while (i < metadata->datos.size() && metadata->datos[i] != '\n') lbaStr += metadata->datos[i++];
        if (i < metadata->datos.size() && metadata->datos[i] == '\n') i++;

        if (!nombre.empty() && !lbaStr.empty()) {
            esquemas.push_back({nombre, stoi(lbaStr)});
        } else {
            break; // No hay más esquemas que leer
        }
    }
    buffer->bufferPool->liberarPagina(0);

    // ## PASO 2: Para cada esquema encontrado, reconstruir sus índices ##
    for (const auto& schema_info : esquemas) {
        string nombreEsquema = schema_info.first;
        cout << "-> Reconstruyendo indices para el esquema: '" << nombreEsquema << "'" << endl;
        
        // --- Obtener la info de este esquema ---
        vector<string> atributosK;
        vector<int> bytesMaxK;
        int tamRegistroK, LBAesquema, baseDatosK;
        vector<string> tiposK; 
        if (!obtenerDatosEsquema(nombreEsquema, atributosK, tiposK, bytesMaxK, tamRegistroK, LBAesquema, baseDatosK)) {
            continue; // Si falla, pasar al siguiente esquema
        }

        // --- Crear los índices vacíos en memoria (para ID e ISBN) ---
        if (atributosK.size() >= 2) {
            indices[nombreEsquema + "." + atributosK[0]] = make_unique<ExtendibleHash>();
            indices[nombreEsquema + "." + atributosK[1]] = make_unique<ExtendibleHash>();
        } else { continue; } // Esquema no válido

        // --- Leer todos los registros de la tabla y llenar los índices ---
        int currentLBA = LBAesquema;
        Bloque* currentBlock = buffer->obtenerBloque(currentLBA, 'L', 0);
        while(currentBlock != nullptr) {
            // Calcular offsets para el bloque actual
            int j = 0;
            while (j < currentBlock->datos.size() && currentBlock->datos[j] != '\n') j++; j++;
            if (currentLBA == LBAesquema) {
                 while (j < currentBlock->datos.size() && currentBlock->datos[j] != '\n') j++; j++;
            }
            int indiceBitmapStart = j;
            while (j < currentBlock->datos.size() && currentBlock->datos[j] != '@') j++; j++;
            int indiceBaseRegistros = j;

            int cantRegistrosEnEsteBloque = (currentBlock->datos.size() - indiceBaseRegistros) / tamRegistroK;

            for (int k = 0; k < cantRegistrosEnEsteBloque; ++k) {
                if (currentBlock->datos[indiceBitmapStart + k] == '1') {
                    int offsetRegistro = indiceBaseRegistros + (k * tamRegistroK);
                    pair<int, int> rp = {currentLBA, offsetRegistro};

                    // Leer y re-indexar el ID (atributo 0)
                    string valor_id(currentBlock->datos.begin() + offsetRegistro, currentBlock->datos.begin() + offsetRegistro + bytesMaxK[0]);
                    valor_id.erase(valor_id.find_last_not_of(" ") + 1);
                    indices[nombreEsquema + "." + atributosK[0]]->insert(valor_id, rp);

                    // Leer y re-indexar el ISBN (atributo 1)
                    string valor_isbn(currentBlock->datos.begin() + offsetRegistro + bytesMaxK[0], currentBlock->datos.begin() + offsetRegistro + bytesMaxK[0] + bytesMaxK[1]);
                    valor_isbn.erase(valor_isbn.find_last_not_of(" ") + 1);
                    indices[nombreEsquema + "." + atributosK[1]]->insert(valor_isbn, rp);
                }
            }

            int nextLBA = currentBlock->idsiguiente;
            buffer->bufferPool->liberarPagina(currentLBA);
            currentLBA = nextLBA;
            if (currentLBA != 0) {
                currentBlock = buffer->obtenerBloque(currentLBA, 'L', 0);
            } else {
                currentBlock = nullptr;
            }
        }
    }
    cout << "Reconstruccion de todos los indices finalizada." << endl;
}

void SistemaGestor::imprimirNombresIndicesHash() {
    cout << "Tablas hash (esquemas) en el sistema:" << endl;
    for (const auto& par : indices) {
        cout << "- " << par.first << endl;
    }
}

void SistemaGestor::decrementarStockPorISBN(const string& isbn, const string& nameEsquema, const string& nombreCampoStock) {
    // ## PASO 1: Obtener la información del esquema ##
    vector<string> atributosK;
    vector<int> bytesMaxK;
    vector<string> tiposK;
    int tamRegistroK, LBAesquema, baseDatosK;

    if (!obtenerDatosEsquema(nameEsquema, atributosK, tiposK, bytesMaxK, tamRegistroK, LBAesquema, baseDatosK)) {
        cout << "Error: No se pudo obtener la informacion del esquema '" << nameEsquema << "'." << endl;
        return;
    }

    // ## PASO 2: Usar el índice hash del ISBN para encontrar el registro ##
    string hash_key_isbn = nameEsquema + ".ISBN"; // Asumimos que el campo se llama "ISBN"
    auto it = indices.find(hash_key_isbn);

    if (it == indices.end()) {
        cout << "Error: No existe un indice para el ISBN. No se puede procesar." << endl;
        return;
    }

    auto resultado = it->second->find(isbn);
    if (!resultado) {
        cout << "Error: No se encontró ningún registro con el ISBN " << isbn << "." << endl;
        return;
    }

    // ## PASO 3: Acceder al bloque y al campo de stock ##
    pair<int, int> puntero = *resultado;
    int lba = puntero.first;
    int offset = puntero.second;

    Bloque* bloque = buffer->obtenerBloque(lba, 'W', 0); // Abrir en modo ESCRITURA
    if (!bloque) {
        cout << "Error: No se pudo obtener el bloque LBA " << lba << "." << endl;
        return;
    }

    // Calcular la posición del campo de stock dentro del registro
    int offset_campo_stock = 0;
    int tamano_campo_stock = 0;
    int indice_campo_stock = -1;

    for (int i = 0; i < atributosK.size(); ++i) {
        if (atributosK[i] == nombreCampoStock) {
            indice_campo_stock = i;
            tamano_campo_stock = bytesMaxK[i];
            break;
        }
        offset_campo_stock += bytesMaxK[i];
    }
    
    // Validaciones
    if (indice_campo_stock == -1) {
        cout << "Error: El campo de stock '" << nombreCampoStock << "' no existe en el esquema." << endl;
        buffer->bufferPool->liberarPagina(lba);
        return;
    }
    if (tiposK[indice_campo_stock] != "int") {
        cout << "Error: El campo '" << nombreCampoStock << "' no es de tipo entero." << endl;
        buffer->bufferPool->liberarPagina(lba);
        return;
    }

    // ## PASO 4: Leer, verificar y actualizar el valor ##
    int pos_inicio_stock = offset + offset_campo_stock;
    string valor_actual_str(bloque->datos.begin() + pos_inicio_stock, bloque->datos.begin() + pos_inicio_stock + tamano_campo_stock);
    
    try {
        int valor_actual = stoi(valor_actual_str);

        if (valor_actual <= 0) {
            cout << "ERROR, AGOTADO" << endl;
        } else {
            // Decrementar el valor
            int nuevo_valor = valor_actual - 1;

            // Convertir el nuevo valor a string con el padding correcto
            stringstream ss;
            ss << left << setw(tamano_campo_stock) << nuevo_valor;
            string nuevo_valor_str = ss.str();

            // Escribir el nuevo valor de vuelta en el bloque
            for (int i = 0; i < tamano_campo_stock; ++i) {
                bloque->datos[pos_inicio_stock + i] = nuevo_valor_str[i];
            }
            cout << "PROCESO VALIDO" << endl;
        }
    } catch (const std::exception& e) {
        cout << "Error al procesar el valor del stock." << endl;
    }
    
    buffer->bufferPool->liberarPagina(lba); // Guardar cambios y liberar la página
}

void SistemaGestor::modificarValorPorISBN(const string& isbn, const string& nameEsquema, const string& campoAModificar, const string& nuevoValorStr) {
    // ## PASO 1: Obtener la información del esquema ##
    vector<string> atributosK;
    vector<int> bytesMaxK;
    vector<string> tiposK;
    int tamRegistroK, LBAesquema, baseDatosK;

    if (!obtenerDatosEsquema(nameEsquema, atributosK, tiposK, bytesMaxK, tamRegistroK, LBAesquema, baseDatosK)) {
        cout << "Error: No se pudo obtener la informacion del esquema '" << nameEsquema << "'." << endl;
        return;
    }

    // ## PASO 2: Usar el índice del ISBN para encontrar el registro ##
    string hash_key_isbn = nameEsquema + ".ISBN";
    auto it_isbn = indices.find(hash_key_isbn);
    if (it_isbn == indices.end()) {
        cout << "Error: No existe un indice para el ISBN. No se puede procesar." << endl;
        return;
    }

    auto resultado = it_isbn->second->find(isbn);
    if (!resultado) {
        cout << "Error: No se encontró ningún registro con el ISBN " << isbn << "." << endl;
        return;
    }

    // ## PASO 3: Acceder al bloque y localizar el campo a modificar ##
    pair<int, int> puntero = *resultado;
    int lba = puntero.first;
    int offset = puntero.second;

    Bloque* bloque = buffer->obtenerBloque(lba, 'W', 0); // Modo ESCRITURA
    if (!bloque) {
        cout << "Error: No se pudo obtener el bloque LBA " << lba << "." << endl;
        return;
    }

    // Calcular la posición y tamaño del campo a modificar
    int offset_en_registro = 0;
    int tamano_campo = 0;
    string tipo_campo = "";
    bool campo_encontrado = false;
    for (int i = 0; i < atributosK.size(); ++i) {
        if (atributosK[i] == campoAModificar) {
            tamano_campo = bytesMaxK[i];
            tipo_campo = tiposK[i];
            campo_encontrado = true;
            break;
        }
        offset_en_registro += bytesMaxK[i];
    }
    
    if (!campo_encontrado) {
        cout << "Error: El campo '" << campoAModificar << "' no existe en el esquema." << endl;
        buffer->bufferPool->liberarPagina(lba);
        return;
    }

    // ## PASO 4: Actualizar el índice del campo modificado (si existe) ##
    string hash_key_modificado = nameEsquema + "." + campoAModificar;
    auto it_modificado = indices.find(hash_key_modificado);
    if (it_modificado != indices.end()) {
        // Leer el valor antiguo para poder borrarlo del índice
        string valor_antiguo_str(bloque->datos.begin() + offset + offset_en_registro,
                                 bloque->datos.begin() + offset + offset_en_registro + tamano_campo);
        
        size_t last = valor_antiguo_str.find_last_not_of(" ");
        valor_antiguo_str = (last == string::npos) ? "" : valor_antiguo_str.substr(0, last + 1);

        if (!valor_antiguo_str.empty()) {
            it_modificado->second->remove(valor_antiguo_str); // Borra la entrada antigua
        }
        it_modificado->second->insert(nuevoValorStr, puntero); // Inserta la entrada nueva
        cout << "-> Indice '" << hash_key_modificado << "' actualizado." << endl;
    }
    
    // ## PASO 5: Escribir el nuevo valor en el bloque ##
    string valor_formateado;
    if (tipo_campo == "int" || tipo_campo == "float") {
        stringstream ss;
        ss << left << setw(tamano_campo) << nuevoValorStr;
        valor_formateado = ss.str();
    } else { // Para strings u otros tipos
        valor_formateado = nuevoValorStr;
        valor_formateado.resize(tamano_campo, ' '); // Asegurar padding
    }
    
    int pos_inicio_campo = offset + offset_en_registro;
    for (int i = 0; i < tamano_campo; ++i) {
        bloque->datos[pos_inicio_campo + i] = valor_formateado[i];
    }

    cout << "Registro con ISBN " << isbn << " actualizado exitosamente." << endl;
    buffer->bufferPool->liberarPagina(lba); // Guardar cambios y liberar
}