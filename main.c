#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "afnNoDet.c"
#include "afDet.c"
#include "parserAST.c"

//variables globales compartidas con el parser
char string[64];
const char *cursor;


// funciones del arbol
const char *cursor;

//funcion para crear un nodo hoja
Node* createLeaf(char symbol) {
    Node* n = (Node*)malloc(sizeof(Node));
    n->type = symbol;
    n->left = NULL;
    n->right = NULL;
    return n;
}

// funcion para crear un nodo interno
Node* createNode(char op, Node* left, Node* right) {
    Node* n = (Node*)malloc(sizeof(Node));
    n->type = op;
    n->left = left;
    n->right = right;
    return n;
}

Node* parseExpr(); //adelantada

Node* parseFactor() {
    if (*cursor == '(') {
        cursor++;
        Node* inside = parseExpr();
        if (*cursor == ')') cursor++;
        return inside;
    }
    if ((*cursor >= 'a' && *cursor <= 'z') || (*cursor >= '0' && *cursor <= '9') || *cursor == 'E') {
        Node* leaf = createLeaf(*cursor);
        cursor++;
        return leaf;
    }
    return NULL;
}

Node* parseStar() {
    Node* base = parseFactor();
    while (cursor != NULL && *cursor == '*') {
        cursor++;
        base = createNode('*', base, NULL); //el hijo derecho queda en NULL por ser unario
    }
    return base;
}

Node* parseTerm() {
    Node* left = parseStar();
    // condicion extendida para capturar el nuevo alfabeto en la concatenación implícita o explícita
    while (*cursor == '.' || (*cursor >= 'a' && *cursor <= 'z') ||
           (*cursor >= '0' && *cursor <= '9') || *cursor == 'E' || *cursor == '(') {
        if (*cursor == '.') cursor++;
        Node* right = parseStar();
        if (right == NULL) break;
        left = createNode('.', left, right);
    }
    return left;
}

Node* parseExpr() {
    Node* left = parseTerm();
    while (*cursor == '|') {
        cursor++; // Consumir '|'
        Node* right = parseTerm();
        left = createNode('|', left, right);
    }
    return left;
}

// aca viajo por el arbol recursivamente y se escribe el archivo
int generarDOT_Helper(Node *raiz, FILE *archivo, int *contador) {
    if (raiz == NULL) return -1;

    //le asignamos un numero de identificación unico al nodo actual
    int idActual = (*contador)++;

    // escribo en el archivo el nombre del nodo y su etiqueta
    fprintf(archivo, "N%d[label=\"%c\"];\n", idActual, raiz->type);

    // si tiene hijo izquierdo viajamos hacia el y dibujamos la flecha de conexión
    if (raiz->left != NULL) {
        int idIzquierdo = generarDOT_Helper(raiz->left, archivo, contador);
        fprintf(archivo, "N%d -> N%d;\n", idActual, idIzquierdo);
    }

    // si tiene hijo derecho hacemos lo mismo
    if (raiz->right != NULL) {
        int idDerecho = generarDOT_Helper(raiz->right, archivo, contador);
        fprintf(archivo, "N%d -> N%d;\n", idActual, idDerecho);
    }

    // devolvemos el id de este nodo para que su padre sepa a quien apuntar
    return idActual;
}

// funcion principal que crea el archivo y escribe el encabezado y el cierre
void exportarDOT(Node *raiz, const char *nombreArchivo) {
    FILE *archivo = fopen(nombreArchivo, "w");
    if (!archivo) {
        printf("Error: No se pudo crear el archivo DOT.\n");
        return;
    }

    fprintf(archivo, "digraph G {\n");

    int contadorIds = 0;
    // llamamos al ayudante para que recorra todo el arbol
    generarDOT_Helper(raiz, archivo, &contadorIds);

    // ultima linea obligatoria
    fprintf(archivo, "}\n");

    fclose(archivo);
    printf("\n[Archivo DOT generado con exito]: %s\n", nombreArchivo);
}

void printAST(Node* root, int level) {
    if (root == NULL) return;
    for (int i = 0; i < level; i++) printf("  ");
    printf("%c\n", root->type);
    printAST(root->left, level + 1);
    printAST(root->right, level + 1);
}

void exportarafndot(AFN afn, const char *nombreArchivo);
AFD afntoafd(AFN afn);
void exportarafddot(AFD afd, const char *nombreArchivo);
int simularAFD(AFD afd, const char *cadena);


int main() {
    //lee la expresion usando la variable global 'string' que comparte el parser
    printf("Ingrese expresion regular (ej: a.b*|c): ");
    scanf("%s", string);
    cursor = string; // se reinicia el cursor al principio de la cadena

    // llama al al nuevo parser jerárquico LL(1)
    Node* mi_arbol = E();

    // evaluamos si el nuevo parser armo el árbol y consumio toda la cadena
    if (mi_arbol != NULL && *cursor == '\0') {
        printf("\n[OK] Arbol Binario (AST) generado correctamente.\n");
        printAST(mi_arbol, 0);

        // exporto el grafico del árbol
        exportarDOT(mi_arbol, "arbol.dot");

        // envio el nuevo arbol a Thompson
        printf("\n[Procesando] Enviando el arbol a afnNoDet.c para Thompson...\n");
        AFN afnResultante = construirThompson(mi_arbol);

        printf("\nEl proceso de Thompson finalizo correctamente.\n");

        // salida DOT del AFN
        exportarafndot(afnResultante, "automata.dot");

        // convertimos a AFD determinista
        AFD afdResultante = afntoafd(afnResultante);
        printf("[Exito] conversion a AFD finalizada.\n");

        // exportamos el AFD determinista final
        exportarafddot(afdResultante, "automata_det.dot");

        char cadena_prueba[64];

        while (1) {
            printf("\nIngrese una cadena para evaluar (o escriba 'salir' para terminar): ");
            scanf("%s", cadena_prueba);

            // condicion de quiebre para salir del bucle infinito
            if (strcmp(cadena_prueba, "salir") == 0) {
                printf("Saliendo del evaluador. ¡Trabajo terminado!\n");
                break;
            }

            // llamamos al motor de simulación iterativo que pegamos en afDet.c
            if (simularAFD(afdResultante, cadena_prueba)) {
                printf("ACEPTADA\n", cadena_prueba);
            } else {
                printf("RECHAZADA\n", cadena_prueba);
            }
        }

    } else {
        printf("\nError: Estructura de expresion invalida o error en el Parsing.\n");
    }

    return 0;
}
