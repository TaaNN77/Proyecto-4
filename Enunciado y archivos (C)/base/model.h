#ifndef MODEL_H
#define MODEL_H

#include "math_ops.h"

/* 3D Vertex representation */
typedef struct {
    num_t x;
    num_t y;
    num_t z;
} Vertex3D;

/* Wireframe Edge representation connecting two vertex indices */
typedef struct {
    int v0;
    int v1;
} Edge;

/* 3D Polygon / Model container */
typedef struct {
    Vertex3D *vertices;
    int vertex_count;
    int vertex_capacity;

    Edge *edges;
    int edge_count;
    int edge_capacity;
} Model;

/* Model creation and destruction */
Model *model_create(void);
void model_free(Model *model);

/* Add geometry */
int model_add_vertex(Model *model, num_t x, num_t y, num_t z);
int model_add_edge(Model *model, int v0, int v1);

/* Load model from a text file with vertex struct syntax (desktop only) */
Model *model_load_from_file(const char *filename);

/*
 * Embedded / Microcontroller provision:
 * Load model from hardcoded vertex and edge tables in code (no filesystem needed).
 */
Model *model_load_hardcoded(void);

/* Print model statistics */
void model_print_summary(const Model *model);

#endif /* MODEL_H */
