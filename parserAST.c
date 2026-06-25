#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//le avisamos al compilador que estas variables y funciones existen en los otros archivos del proyecto.

extern const char *cursor;
extern char string[64];

Node* createLeaf(char symbol);
Node* createNode(char op, Node* left, Node* right);


// prototipos de las funciones del parser para que se conozcan entre si
Node* E();
Node* Edash(Node *left_inherited);
Node* T();
Node* Tdash(Node *left_inherited);
Node* F();
Node* Fdash(Node *left_inherited);
Node* P();

// regla: E -> T E'
Node* E(){
    switch (*cursor) {
        case 'a':
        case 'b':
        case 'c':
        case 'E':
        case '(':
            printf("%-16s E -> T E'\n", cursor);
            Node *left_node = T();
            if (left_node != NULL) {
                return Edash(left_node);
            }
            return NULL;
        default:
            return NULL;
    }
}

// regla: E' -> | T E' | $
Node* Edash(Node *left_inherited){
    switch (*cursor) {
        case '|':
            printf("%-16s E' -> | T E'\n", cursor);
            cursor++;

            Node *right_node = T();
            if (right_node != NULL) {
                Node *current_or_node = createNode('|', left_inherited, right_node);
                return Edash(current_or_node);
            }
            return NULL;
       case ')':
       case '\0':
            printf("%-16s E' -> $\n", cursor);
            return left_inherited;
       default:
            return NULL;
    }
}

// regla: T -> F T'
Node* T(){
    switch (*cursor) {
        case 'a':
        case 'b':
        case 'c':
        case 'E':
        case '(':
            printf("%-16s T -> F T'\n", cursor);
            Node *left_node = F();
            if (left_node != NULL) {
                return Tdash(left_node);
            }
            return NULL;
        default:
            return NULL;
    }
}

// regla: T' -> . F T' | $
Node* Tdash(Node *left_inherited){
    switch (*cursor) {
        case '.':
            printf("%-16s T' -> . F T'\n", cursor);
            cursor++;

            Node *right_node = F();
            if (right_node != NULL) {
                Node *current_dot_node = createNode('.', left_inherited, right_node);
                return Tdash(current_dot_node);
            }
            return NULL;
       case '|':
       case ')':
       case '\0':
            printf("%-16s T' -> $\n", cursor);
            return left_inherited;
       default:
            return NULL;
    }
}

// regla: F -> P F'
Node* F(){
    switch (*cursor) {
        case 'a':
        case 'b':
        case 'c':
        case 'E':
        case '(':
            printf("%-16s F -> P F'\n", cursor);
            Node *left_node = P();
            if (left_node != NULL) {
                return Fdash(left_node);
            }
            return NULL;
        default:
            return NULL;
    }
}

// regla: F' -> * F' | $
Node* Fdash(Node *left_inherited){
    switch (*cursor) {
        case '*':
            printf("%-16s F' -> * F' \n", cursor);
            cursor++;

            Node *star_node = createNode('*', left_inherited, NULL);
            return Fdash(star_node);
      case '|':
      case '.':
      case ')':
      case '\0':
            printf("%-16s F' -> $\n", cursor);
            return left_inherited;
      default:
            return NULL;
    }
}

// regla: P -> ( E ) | a | b | c
Node* P(){
    switch (*cursor) {
        case '(':
            printf("%-16s P -> ( E )\n", cursor);
            cursor++;

            Node *inside_expr = E();
            if (inside_expr != NULL) {
                if (*cursor == ')') {
                    cursor++;
                    return inside_expr;
                }
            }
            return NULL;
        case 'a':
        case 'b':
        case 'c':
        case 'E':
            printf("%-16s P -> %c\n", cursor, *cursor);
            Node *leaf = createLeaf(*cursor);
            cursor++;
            return leaf;
        default:
            return NULL;
    }
}
