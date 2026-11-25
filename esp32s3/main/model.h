#ifndef MODEL_H
#define MODEL_H

#include "math_ops.h"

// Representación de los vértices 3D: 
typedef struct {
    num_t x;
    num_t y;
    num_t z;
} Vertex3D;

// Wireframe (Aristas): indice de vertices
typedef struct {
    int v0;
    int v1;
} Edge;

// Modelo: punteros a las tablas fijas
typedef struct {
    const Vertex3D *vertices;
    int vertex_count;

    const Edge *edges;
    int edge_count;
} Model;

// El cubo se define en model.c
extern const Model cube_model;

#endif // MODEL_H