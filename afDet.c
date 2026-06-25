#include <stdio.h>
#include <stdlib.h>


typedef struct EstadoAFD {
    int id;
    int esfinal;
    int estadosafn[500];
    int cantestadosafn;
    struct TransicionAFD *transiciones;
} EstadoAFD;

typedef struct TransicionAFD {
    char simbolo;
    EstadoAFD *destino;
    struct TransicionAFD *siguiente;
} TransicionAFD;

typedef struct AFD {
    EstadoAFD *inicio;
} AFD;

void clausura_individual(Estado *actual, int conjunto[], int *tam);
void moverconjunto(AFN afn, int conjuntoentrada[], int tamentrada, char simbolo, int conjuntoresultado[], int *tamresultado);


// calcula la clausura epsilon de un solo estado del afn
void clausura_individual(Estado *actual, int conjunto[], int *tam) {
    if (actual == NULL) return;

    // si el estado ya esta en el conjunto, no lo procesamos de nuevo
    for (int i = 0; i < *tam; i++) {
        if (conjunto[i] == actual->id) return;
    }

    // agregamos el estado actual al conjunto
    conjunto[*tam] = actual->id;
    (*tam)++;

    // buscamos transiciones con E para seguir recorriendo
    for (Transicion *t = actual->transiciones; t != NULL; t = t->siguiente) {
        if (t->simbolo == 'E') {
            clausura_individual(t->destino, conjunto, tam);
        }
    }
}


// buscar un puntero de estado dentro de la red del AFN por su ID
Estado* buscarEstadoPorId(Estado *actual, int id_buscado, int visitados[]) {
    if (actual == NULL || visitados[actual->id]) return NULL;
    if (actual->id == id_buscado) return actual;

    visitados[actual->id] = 1; // Marcamos para evitar bucles infinitos

    for (Transicion *t = actual->transiciones; t != NULL; t = t->siguiente) {
        Estado *resultado = buscarEstadoPorId(t->destino, id_buscado, visitados);
        if (resultado != NULL) return resultado;
    }
    return NULL;
}


// busca dinamicamente los estados en el AFN antes de transicionar
void moverconjunto(AFN afn, int conjuntoentrada[], int tamentrada, char simbolo, int conjuntoresultado[], int *tamresultado) {
    *tamresultado = 0;

    // Por cada ID de estado que guardamos en nuestra caja actual...
    for (int i = 0; i < tamentrada; i++) {
        int id_a_buscar = conjuntoentrada[i];

        // rastreamos el puntero de memoria real del estado en el laberinto del AFN
        int visitados[500] = {0};
        Estado *estado_real = buscarEstadoPorId(afn.inicio, id_a_buscar, visitados);

        // si lo encontramos y tiene puertas de salida fisicaas
        if (estado_real != NULL) {
            for (Transicion *t = estado_real->transiciones; t != NULL; t = t->siguiente) {
                if (t->simbolo == simbolo) {

                    // control de duplicados
                    int ya_existe = 0;
                    for (int j = 0; j < *tamresultado; j++) {
                        if (conjuntoresultado[j] == t->destino->id) {
                            ya_existe = 1;
                            break;
                        }
                    }

                    if (!ya_existe) {
                        conjuntoresultado[*tamresultado] = t->destino->id;
                        (*tamresultado)++;
                    }
                }
            }
        }
    }
}


//algoritmo de construccion de subconjuntos
AFD afntoafd(AFN afn) {
    AFD afd_resultado;
    afd_resultado.inicio = NULL;


    printf("\nConvirtiendo AFN a AFD mediante construccion de subconjuntos\n");

    if (afn.inicio == NULL) return afd_resultado;

    // lista de control para saber que estados vamos descubriendo
    EstadoAFD *cajas[100];
    int cant_cajas = 0;
    int cont_id = 0; // para nombrar u0, u1, u2

    // calculamos la clausura del estado inicial del afn para armar u0
    int conjunto_u0[500];
    int tam_u0 = 0;
    clausura_individual(afn.inicio, conjunto_u0, &tam_u0);

    // revisamos si el estado final de thompson quedo atrapado adentro de u0
    int u0_es_final = 0;
    for (int i = 0; i < tam_u0; i++) {
        if (conjunto_u0[i] == afn.fin->id) u0_es_final = 1;
    }

    // fabricamos fisicamente el estado u0 en memoria
    EstadoAFD *u0 = (EstadoAFD *)malloc(sizeof(EstadoAFD));
    u0->id = cont_id++;
    u0->esfinal = u0_es_final;
    u0->cantestadosafn = tam_u0;
    u0->transiciones = NULL;
    for (int i = 0; i < tam_u0; i++) u0->estadosafn[i] = conjunto_u0[i];

    // guardamos u0 como la raiz del afd y lo metemos en la lista de revision
    afd_resultado.inicio = u0;
    cajas[cant_cajas++] = u0;

    // bucle grande que analiza las transiciones para cada letra del alfabeto
    for (int i = 0; i < cant_cajas; i++) {
        EstadoAFD *caja_actual = cajas[i];

        // definimos el alfabeto de tu automata
        char alfabeto[3] = {'a', 'b', 'c'};

        for (int a = 0; a < 3; a++) {
            char letra = alfabeto[a];

            int conjunto_mov[500];
            int tam_mov = 0;

            // llamamos a tu funcion moverconjunto con la letra actual
            moverconjunto(afn, caja_actual->estadosafn, caja_actual->cantestadosafn, letra, conjunto_mov, &tam_mov);

            // si se llego a algun lado, procesamos ese nuevo grupo
            if (tam_mov > 0) {
                int conjunto_clausura[500];
                int tam_clausura = 0;

                // calculamos la clausura gratis para los estados destino encontrados
                for (int m = 0; m < tam_mov; m++) {
                    int sub_conj[500];
                    int sub_tam = 0;
                    int visitados_clausura[500] = {0};

                    // buscamos el estado real en el AFN por su ID
                    Estado *est_dest = buscarEstadoPorId(afn.inicio, conjunto_mov[m], visitados_clausura);

                    // calculo la clausura épsilon real a ese estado
                    clausura_individual(est_dest, sub_conj, &sub_tam);

                    // juntamos los resultados en el conjunto principal sin duplicados
                    for (int sc = 0; sc < sub_tam; sc++) {
                        int dup = 0;
                        for (int cc = 0; cc < tam_clausura; cc++) {
                            if (conjunto_clausura[cc] == sub_conj[sc]) dup = 1;
                        }
                        if (!dup) conjunto_clausura[tam_clausura++] = sub_conj[sc];
                    }
                }

                // chequeamos si este grupo de estados ya existia en otra caja vieja
                int id_ya_existia = -1;
                for (int c = 0; c < cant_cajas; c++) {
                    if (cajas[c]->cantestadosafn == tam_clausura) {
                        int identicos = 1;
                        for (int x = 0; x < tam_clausura; x++) {
                            int encontrado = 0;
                            for (int y = 0; y < tam_clausura; y++) {
                                if (cajas[c]->estadosafn[y] == conjunto_clausura[x]) encontrado = 1;
                            }
                            if (!encontrado) identicos = 0;
                        }
                        if (identicos) {
                            id_ya_existia = c;
                            break;
                        }
                    }
                }

                // si el grupo es nuevo creamos una caja, sino apuntamos a la vieja
                EstadoAFD *caja_destino = NULL;

                if (id_ya_existia == -1) {
                    int es_final_nuevo = 0;
                    for (int k = 0; k < tam_clausura; k++) {
                        if (conjunto_clausura[k] == afn.fin->id) es_final_nuevo = 1;
                    }

                    caja_destino = (EstadoAFD *)malloc(sizeof(EstadoAFD));
                    caja_destino->id = cont_id++;
                    caja_destino->esfinal = es_final_nuevo;
                    caja_destino->cantestadosafn = tam_clausura;
                    caja_destino->transiciones = NULL;
                    for (int k = 0; k < tam_clausura; k++) {
                        caja_destino->estadosafn[k] = conjunto_clausura[k];
                    }

                    // metemos la caja nueva al final de la fila para revisarla despues
                    cajas[cant_cajas++] = caja_destino;
                } else {
                    caja_destino = cajas[id_ya_existia];
                }

                // creamos y enlazamos la nueva flecha determinista
                TransicionAFD *nueva_t = (TransicionAFD *)malloc(sizeof(TransicionAFD));
                nueva_t->simbolo = letra;
                nueva_t->destino = caja_destino;

                nueva_t->siguiente = caja_actual->transiciones;
                caja_actual->transiciones = nueva_t;
            }
        }
    }

    return afd_resultado;
}

void exportarafddot(AFD afd, const char *nombreArchivo) {
    FILE *f = fopen(nombreArchivo, "w");
    if (!f) {
        printf("Error: No se pudo crear el archivo DOT del AFD.\n");
        return;
    }

    fprintf(f, "digraph G {\n");
    fprintf(f, "  inic [shape=point];\n");

    if (afd.inicio != NULL) {
        fprintf(f, "  inic -> U%d;\n", afd.inicio->id);

        // hacemos un recorrido simple de las cajas del AFD para imprimir sus flechas
        EstadoAFD *actual = afd.inicio;

        // recorremos las transiciones del estado inicial y subyacentes
        for (TransicionAFD *t = actual->transiciones; t != NULL; t = t->siguiente) {
            fprintf(f, "  U%d -> U%d [label=\"%c\"];\n", actual->id, t->destino->id, t->simbolo);
        }

        if (actual->esfinal) {
            fprintf(f, "  U%d [shape=doublecircle];\n", actual->id);
        }
    }

    fprintf(f, "}\n");
    fclose(f);
    printf("\n[Archivo DOT del AFD generado con exito]: %s\n", nombreArchivo);
}

int simularAFD(AFD afd, const char *cadena);

int simularAFD(AFD afd, const char *cadena) {
    if (afd.inicio == NULL) {
        printf("[DEBUG] El AFD no tiene un estado inicial válido.\n");
        return 0;
    }

    EstadoAFD *estado_actual = afd.inicio;
    int i = 0;

    printf("[DEBUG] Iniciando simulacion en el estado raiz U%d\n", estado_actual->id);

    while (cadena[i] != '\0') {
        char letra_actual = cadena[i];
        int transicion_encontrada = 0;

        TransicionAFD *t = estado_actual->transiciones;

        // busco en las flechas del estado donde estamos parados actualmente
        while (t != NULL) {
            if (t->simbolo == letra_actual) {

                estado_actual = t->destino;
                transicion_encontrada = 1;
                break;
            }
            t = t->siguiente;
        }

        // si una letra no tiene camino de escape en este estado, se muere
        if (!transicion_encontrada) {
            return 0;
        }
        i++;
    }


    return (estado_actual->esfinal == 1);
}
