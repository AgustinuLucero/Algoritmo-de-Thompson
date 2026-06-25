#include <stdio.h>
#include <stdlib.h>

// comparte la estructura del Nodo del arbol para poder recibirlo
typedef struct Node {
    char type; // guarda el operador
    struct Node *left; // hijo izquierdo
    struct Node *right; // hijo derecho
} Node;

// estructura del automata
typedef struct Estado {
    int id;
    int esFinal;
    struct Transicion *transiciones;
} Estado;

typedef struct Transicion {
    char simbolo;
    Estado *destino;
    struct Transicion *siguiente;
} Transicion;

typedef struct AFN {
    Estado *inicio;
    Estado *fin;
} AFN;

int contadorEstados = 0;

// fabrico un estado vacio para el automata
Estado* crearEstado(int esFinal) {
    Estado *e = (Estado *)malloc(sizeof(Estado));
    e->id = contadorEstados++;
    e->esFinal = esFinal;
    e->transiciones = NULL;
    return e;
}

// una transicion entre dos estados
void agregarTransicion(Estado *origen, char simbolo, Estado *destino) {
    Transicion *t = (Transicion *)malloc(sizeof(Transicion));
    t->simbolo = simbolo;
    t->destino = destino;
    t->siguiente = origen->transiciones;
    origen->transiciones = t;
}

// union
AFN unionAFN(AFN A, AFN B) {
    AFN resultado;
    resultado.inicio = crearEstado(0);
    resultado.fin = crearEstado(1);
    A.fin->esFinal = 0;
    B.fin->esFinal = 0;
    agregarTransicion(resultado.inicio, 'E', A.inicio);
    agregarTransicion(resultado.inicio, 'E', B.inicio);
    agregarTransicion(A.fin, 'E', resultado.fin);
    agregarTransicion(B.fin, 'E', resultado.fin);
    return resultado;
}

// concatenacion
AFN concatenacionAFN(AFN A, AFN B) {
    AFN resultado;
    resultado.inicio = A.inicio;
    resultado.fin = B.fin;
    A.fin->esFinal = 0;
    agregarTransicion(A.fin, 'E', B.inicio);
    return resultado;
}

// clausura de kleene
AFN clausuraAFN(AFN A) {
    AFN resultado;
    resultado.inicio = crearEstado(0);
    resultado.fin = crearEstado(1);
    A.fin->esFinal = 0;
    agregarTransicion(resultado.inicio, 'E', A.inicio);
    agregarTransicion(A.fin, 'E', resultado.fin);
    agregarTransicion(A.fin, 'E', A.inicio);
    agregarTransicion(resultado.inicio, 'E', resultado.fin);
    return resultado;
}

// fabrico el afn de una sola hoja
AFN crearAFNBasico(char simbolo) {
    AFN afn;
    afn.inicio = crearEstado(0);
    afn.fin = crearEstado(1);
    agregarTransicion(afn.inicio, simbolo, afn.fin);
    return afn;
}

// funcion principal que llamara main.c para procesar el arbol
AFN construirThompson(Node* raiz) {
    if (raiz == NULL) {
        AFN vacio = {NULL, NULL};
        return vacio;
    }
    if (raiz->left == NULL && raiz->right == NULL) {
        return crearAFNBasico(raiz->type);
    }
    AFN izq = construirThompson(raiz->left);
    AFN der = construirThompson(raiz->right);

    switch (raiz->type) {
        case '|': return unionAFN(izq, der);
        case '.': return concatenacionAFN(izq, der);
        case '*': return clausuraAFN(izq);
        default: return izq;
    }
}


void escribirtransicionesdot(Estado *actual, FILE *f, int visitados[]) {
    if (actual == NULL || visitados[actual->id]) return;
    visitados[actual->id] = 1;

    for (Transicion *t = actual->transiciones; t != NULL; t = t->siguiente) {
        fprintf(f, "  q%d -> q%d [label=\"%c\"];\n", actual->id, t->destino->id, t->simbolo);
        escribirtransicionesdot(t->destino, f, visitados);
    }
}

void escribirfinalesdot(Estado *actual, FILE *f, int visitados[]) {
    if (actual == NULL || visitados[actual->id]) return;
    visitados[actual->id] = 1;

    if (actual->esFinal) {
        fprintf(f, "  q%d [shape=doublecircle];\n", actual->id);
    }

    for (Transicion *t = actual->transiciones; t != NULL; t = t->siguiente) {
        escribirfinalesdot(t->destino, f, visitados);
    }
}

// funcion principal que llamara el main para exportar el afn
void exportarafndot(AFN afn, const char *nombreArchivo) {
    FILE *archivo = fopen(nombreArchivo, "w");
    if (!archivo) return;

    fprintf(archivo, "digraph G {\n");
    fprintf(archivo, "  inic [shape=point];\n");

    if (afn.inicio != NULL) {
        fprintf(archivo, "  inic -> q%d;\n", afn.inicio->id);

        int visitados[500] = {0};
        escribirtransicionesdot(afn.inicio, archivo, visitados);

        for (int i = 0; i < 500; i++) visitados[i] = 0;
        escribirfinalesdot(afn.inicio, archivo, visitados);
    }

    fprintf(archivo, "}\n");
    fclose(archivo);
    printf("\n[Archivo DOT del automata generado con exito]: %s\n", nombreArchivo);
}
