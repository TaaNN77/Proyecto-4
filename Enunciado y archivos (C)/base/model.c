#include "model.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define INITIAL_CAPACITY 16

Model *model_create(void) {
    Model *model = (Model *)malloc(sizeof(Model));
    if (!model) {
        perror("Failed to allocate Model");
        return NULL;
    }

    model->vertex_count = 0;
    model->vertex_capacity = INITIAL_CAPACITY;
    model->vertices = (Vertex3D *)malloc(sizeof(Vertex3D) * model->vertex_capacity);

    model->edge_count = 0;
    model->edge_capacity = INITIAL_CAPACITY;
    model->edges = (Edge *)malloc(sizeof(Edge) * model->edge_capacity);

    if (!model->vertices || !model->edges) {
        perror("Failed to allocate vertices or edges");
        model_free(model);
        return NULL;
    }

    return model;
}

void model_free(Model *model) {
    if (!model) return;
    if (model->vertices) free(model->vertices);
    if (model->edges) free(model->edges);
    free(model);
}

int model_add_vertex(Model *model, num_t x, num_t y, num_t z) {
    if (!model) return -1;

    if (model->vertex_count >= model->vertex_capacity) {
        int new_cap = model->vertex_capacity * 2;
        Vertex3D *new_v = (Vertex3D *)realloc(model->vertices, sizeof(Vertex3D) * new_cap);
        if (!new_v) {
            perror("Failed to reallocate vertices");
            return -1;
        }
        model->vertices = new_v;
        model->vertex_capacity = new_cap;
    }

    int idx = model->vertex_count++;
    model->vertices[idx].x = x;
    model->vertices[idx].y = y;
    model->vertices[idx].z = z;
    return idx;
}

int model_add_edge(Model *model, int v0, int v1) {
    if (!model) return -1;

    if (model->edge_count >= model->edge_capacity) {
        int new_cap = model->edge_capacity * 2;
        Edge *new_e = (Edge *)realloc(model->edges, sizeof(Edge) * new_cap);
        if (!new_e) {
            perror("Failed to reallocate edges");
            return -1;
        }
        model->edges = new_e;
        model->edge_capacity = new_cap;
    }

    int idx = model->edge_count++;
    model->edges[idx].v0 = v0;
    model->edges[idx].v1 = v1;
    return idx;
}

/*
 * ============================================================================
 * EMBEDDED / MICROCONTROLLER PROVISION (HARDCODED MODEL)
 * ============================================================================
 * When porting this project to a bare-metal microcontroller (e.g. RISC-V):
 *
 * 1. SEPARATION BOUNDARY:
 *    - Bare-metal microcontrollers do not have a standard operating system
 *      or filesystem (<stdio.h> file I/O like fopen(), fgets(), fclose()).
 *    - Everything below this section (trim_whitespace, model_load_from_file)
 *      can be completely REMOVED or excluded from your embedded build.
 *
 * 2. HARDCODED GEOMETRY STORAGE:
 *    - Define the polygon vertices and edges directly in code as constant
 *      arrays stored in Flash/ROM (e.g. HARDCODED_VERTICES and HARDCODED_EDGES).
 *    - If your MCU target does not use dynamic memory (malloc/free), you can
 *      pass these static arrays directly to the renderer pipeline, or use a
 *      statically allocated Model instance.
 *
 * 3. FIXED-POINT SCALING:
 *    - If you adapt the arithmetic to fixed-point (e.g. Q16.16), scale the
 *      vertex coordinates by your fixed-point unit factor (e.g., 1.0 -> 65536).
 * ============================================================================
 */

/* Number of vertices and edges for the reference 3D cube model */
#define HARDCODED_VERTEX_COUNT 8
#define HARDCODED_EDGE_COUNT   12

/*
 * Hardcoded 3D Vertex coordinates for a unit cube (-1 to +1 range).
 * Maps directly to the definitions previously loaded from 'box.txt'.
 */
static const Vertex3D HARDCODED_VERTICES[HARDCODED_VERTEX_COUNT] = {
    /* Front face (Z = +1) */
    { (num_t)-1, (num_t)-1, (num_t) 1 }, /* Vertex 0: Front Bottom Left  */
    { (num_t) 1, (num_t)-1, (num_t) 1 }, /* Vertex 1: Front Bottom Right */
    { (num_t) 1, (num_t) 1, (num_t) 1 }, /* Vertex 2: Front Top Right    */
    { (num_t)-1, (num_t) 1, (num_t) 1 }, /* Vertex 3: Front Top Left     */
    /* Back face (Z = -1) */
    { (num_t)-1, (num_t)-1, (num_t)-1 }, /* Vertex 4: Back Bottom Left   */
    { (num_t) 1, (num_t)-1, (num_t)-1 }, /* Vertex 5: Back Bottom Right  */
    { (num_t) 1, (num_t) 1, (num_t)-1 }, /* Vertex 6: Back Top Right     */
    { (num_t)-1, (num_t) 1, (num_t)-1 }  /* Vertex 7: Back Top Left      */
};

/*
 * Hardcoded Edge connectivity table (pairs of vertex indices).
 * Defines which vertices are joined by wireframe lines.
 */
static const Edge HARDCODED_EDGES[HARDCODED_EDGE_COUNT] = {
    /* Front face square */
    { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 },
    /* Back face square */
    { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 },
    /* Connecting edges (front to back) */
    { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 }
};

/*
 * model_load_hardcoded:
 * Creates and populates a Model container from the hardcoded arrays above.
 * This function can be used on the desktop to test the hardcoded model
 * without requiring 'box.txt', or on an MCU with malloc enabled.
 */
Model *model_load_hardcoded(void) {
    Model *model = model_create();
    if (!model) {
        return NULL;
    }

    for (int i = 0; i < HARDCODED_VERTEX_COUNT; i++) {
        model_add_vertex(model,
                         HARDCODED_VERTICES[i].x,
                         HARDCODED_VERTICES[i].y,
                         HARDCODED_VERTICES[i].z);
    }

    for (int i = 0; i < HARDCODED_EDGE_COUNT; i++) {
        model_add_edge(model,
                       HARDCODED_EDGES[i].v0,
                       HARDCODED_EDGES[i].v1);
    }

    return model;
}

/*
 * ============================================================================
 * DESKTOP FILE SYSTEM PARSER (EXCLUDE FOR EMBEDDED / MCU TARGETS)
 * ============================================================================
 * The functions below require a standard C file system runtime.
 * You can discard or #ifndef EMBEDDED everything below when building for MCU.
 * ============================================================================
 */

static char *trim_whitespace(char *str) {
    while (isspace((unsigned char)*str)) str++;
    if (*str == 0) return str;
    char *end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
    return str;
}

Model *model_load_from_file(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Could not open model file '%s'\n", filename);
        return NULL;
    }

    Model *model = model_create();
    if (!model) {
        fclose(file);
        return NULL;
    }

    char line_buf[256];
    int line_number = 0;

    while (fgets(line_buf, sizeof(line_buf), file)) {
        line_number++;

        /* Strip comments starting with '#' or '//' */
        char *cmt1 = strchr(line_buf, '#');
        if (cmt1) *cmt1 = '\0';
        char *cmt2 = strstr(line_buf, "//");
        if (cmt2) *cmt2 = '\0';

        char *line = trim_whitespace(line_buf);
        if (strlen(line) == 0) {
            continue; /* Skip empty or comment-only lines */
        }

        /* Check for curly brace block: e.g. struct Vertex { x, y, z } */
        char *open_brace = strchr(line, '{');
        char *close_brace = strchr(line, '}');

        if (open_brace && close_brace && close_brace > open_brace) {
            /* Check if this is an edge or face in brace syntax */
            if (strstr(line, "edge") || strstr(line, "Edge")) {
                int v0 = 0, v1 = 0;
                char *content = open_brace + 1;
                *close_brace = '\0';
                if (sscanf(content, " %d , %d", &v0, &v1) == 2 ||
                    sscanf(content, " %d %d", &v0, &v1) == 2) {
                    model_add_edge(model, v0, v1);
                }
            } else {
                /* Assume vertex struct: struct Vertex { x, y, z } */
                *close_brace = '\0';
                char *p = open_brace + 1;
                double coords[3];
                int count = 0;

                while (*p && count < 3) {
                    /* Look for numeric token: handles -1.0, +1.0, 1.0, .5, etc. */
                    if ((isdigit((unsigned char)*p)) ||
                        ((*p == '-' || *p == '+') && (isdigit((unsigned char)p[1]) || p[1] == '.')) ||
                        (*p == '.' && isdigit((unsigned char)p[1]))) {
                        char *next = NULL;
                        coords[count++] = strtod(p, &next);
                        p = next;
                    } else {
                        p++;
                    }
                }

                if (count == 3) {
                    model_add_vertex(model,
                                     num_from_double(coords[0]),
                                     num_from_double(coords[1]),
                                     num_from_double(coords[2]));
                } else {
                    fprintf(stderr, "Warning at line %d: Incomplete vertex struct (found %d numbers, expected 3)\n",
                            line_number, count);
                }
            }
        }
        /* Check for direct edge definitions: e.g. "edge 0 1" or "e 0 1" */
        else if (strncmp(line, "edge", 4) == 0 || strncmp(line, "Edge", 4) == 0) {
            int v0, v1;
            if (sscanf(line, "%*s %d %d", &v0, &v1) == 2) {
                model_add_edge(model, v0, v1);
            }
        }
        else if (line[0] == 'e' && isspace((unsigned char)line[1])) {
            int v0, v1;
            if (sscanf(line, "e %d %d", &v0, &v1) == 2) {
                model_add_edge(model, v0, v1);
            }
        }
        /* Check for face definition: e.g. "face 0 1 2 3" to create a wireframe loop */
        else if (strncmp(line, "face", 4) == 0 || line[0] == 'f') {
            char *p = line;
            while (*p && !isdigit((unsigned char)*p)) p++;

            int f_indices[16];
            int f_count = 0;
            while (*p && f_count < 16) {
                char *next = NULL;
                long idx = strtol(p, &next, 10);
                if (p == next) break;
                f_indices[f_count++] = (int)idx;
                p = next;
            }

            for (int i = 0; i < f_count; i++) {
                int next_i = (i + 1) % f_count;
                model_add_edge(model, f_indices[i], f_indices[next_i]);
            }
        }
        /* Check for fallback vertex lines: "vertex -1.0 1.0 0.5" or "v -1.0 1.0 0.5" */
        else if (strncmp(line, "vertex", 6) == 0 || (line[0] == 'v' && isspace((unsigned char)line[1]))) {
            double x, y, z;
            char *p = line;
            while (*p && !isdigit((unsigned char)*p) && *p != '-' && *p != '+') p++;
            if (sscanf(p, "%lf %lf %lf", &x, &y, &z) == 3) {
                model_add_vertex(model, num_from_double(x), num_from_double(y), num_from_double(z));
            }
        }
    }

    fclose(file);
    return model;
}

void model_print_summary(const Model *model) {
    if (!model) return;
    printf("Model Loaded Summary:\n");
    printf("  Vertices: %d\n", model->vertex_count);
    printf("  Edges:    %d\n", model->edge_count);
    for (int i = 0; i < model->vertex_count; i++) {
        printf("    V[%d] = { x: " NUM_FMT ", y: " NUM_FMT ", z: " NUM_FMT " }\n",
               i,
               model->vertices[i].x,
               model->vertices[i].y,
               model->vertices[i].z);
    }
}
