#include "model.h"

// Vértices del cubo (de -1 a 1 en cada eje)
static const Vertex3D cube_vertices[] = {
    // Cara de enfrente (Z = +1)
    { FIXED(-1), FIXED(-1), FIXED( 1) },  // Vértice 0: frente, abajo, izquierda
    { FIXED( 1), FIXED(-1), FIXED( 1) },  // Vértice 1: frente, abajo, derecha
    { FIXED( 1), FIXED( 1), FIXED( 1) },  // Vértice 2: frente, arriba, derecha
    { FIXED(-1), FIXED( 1), FIXED( 1) },  // Vértice 3: frente, arriba, izquierda

    // Cara de atrás (Z = -1)
    { FIXED(-1), FIXED(-1), FIXED(-1) },  // Vértice 4: atrás, abajo, izquierda
    { FIXED( 1), FIXED(-1), FIXED(-1) },  // Vértice 5: atrás, abajo, derecha
    { FIXED( 1), FIXED( 1), FIXED(-1) },  // Vértice 6: atrás, arriba, derecha
    { FIXED(-1), FIXED( 1), FIXED(-1) }   // Vértice 7: atrás, arriba, izquierda
};

/* Aristas: pares de índices de vértices */
static const Edge cube_edges[] = {
    // Cara de enfrente
    { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 },

    // Cara de atrás
    { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 },

    // Aristas que conectan enfrente con atrás
    { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 }
};

// Modelo del cubo: apunta a los arreglos y guarda cuántos elementos tienen
const Model cube_model = {
    cube_vertices,
    sizeof(cube_vertices) / sizeof(cube_vertices[0]),
    cube_edges,
    sizeof(cube_edges) / sizeof(cube_edges[0])
};