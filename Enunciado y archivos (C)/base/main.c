#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "math_ops.h"
#include "model.h"
#include "renderer.h"

int main(int argc, char *argv[]) {
    const char *input_file = (argc > 1) ? argv[1] : "box.txt";
    const char *output_file = (argc > 2) ? argv[2] : "output.bmp";

    printf("====================================================\n");
    printf("        C Wireframe Manual Polygon Renderer         \n");
    printf("====================================================\n");
    printf("  Input File:     %s\n", input_file);
    printf("  Output Image:   %s (and output.ppm)\n", output_file);
    printf("  Active Type:    %s\n", NUM_TYPE_NAME);
    printf("  Trig Method:    Custom Taylor Polynomial (no standard math.h)\n");
    printf("    cos(25.0°) = " NUM_FMT ", sin(25.0°) = " NUM_FMT "\n",
           approx_cos_deg(num_from_double(25.0)),
           approx_sin_deg(num_from_double(25.0)));
    printf("    cos(35.0°) = " NUM_FMT ", sin(35.0°) = " NUM_FMT "\n",
           approx_cos_deg(num_from_double(35.0)),
           approx_sin_deg(num_from_double(35.0)));
    printf("====================================================\n\n");

    /* 1. Load model from input text file (or hardcoded table for MCU testing) */
    Model *model = NULL;
    if (strcmp(input_file, "--hardcoded") == 0 || strcmp(input_file, "hardcoded") == 0) {
        printf("[1/4] Loading hardcoded geometry (embedded MCU provision)...\n");
        model = model_load_hardcoded();
    } else {
        printf("[1/4] Loading polygon geometry from '%s'...\n", input_file);
        model = model_load_from_file(input_file);
    }
    if (!model) {
        fprintf(stderr, "Fatal: Failed to load model\n");
        return EXIT_FAILURE;
    }
    model_print_summary(model);

    if (model->vertex_count == 0) {
        fprintf(stderr, "Error: No vertices found in '%s'.\n", input_file);
        model_free(model);
        return EXIT_FAILURE;
    }

    /* 2. Configure Framebuffer & Camera */
    const int width = 800;
    const int height = 600;
    printf("\n[2/4] Initializing %dx%d framebuffer...\n", width, height);
    Framebuffer *fb = fb_create(width, height);
    if (!fb) {
        fprintf(stderr, "Fatal: Could not allocate framebuffer.\n");
        model_free(model);
        return EXIT_FAILURE;
    }

    /* Styling colors */
    Color bg_color      = { 20,  24,  35 };  /* Dark elegant slate */
    Color edge_color    = {  0, 220, 255 };  /* Glowing cyan wireframe */
    Color vertex_color  = { 255, 205,  50 };  /* Golden vertex joints */

    fb_clear(fb, bg_color);

    RenderConfig cfg;
    cfg.angle_x_deg      = 25.0;                      /* Pitch angle */
    cfg.angle_y_deg      = 35.0;                      /* Yaw angle */
    cfg.angle_z_deg      = 0.0;                       /* Roll angle */
    cfg.camera_dist      = num_from_double(3.5);      /* Camera distance from origin */
    cfg.focal_scale      = num_from_double(550.0);    /* Focal length projection scale */
    cfg.bg_color         = bg_color;
    cfg.edge_color       = edge_color;
    cfg.vertex_color     = vertex_color;
    cfg.draw_vertex_dots = 1;                         /* Highlight vertices with markers */

    /* 3. Render Wireframe using custom visible math operations */
    printf("[3/4] Rendering wireframe (rotating & projecting with add/sub/mult/divide)...\n");
    math_ops_reset_counters();
    render_wireframe(fb, model, &cfg);

    /* 4. Save output images */
    printf("[4/4] Saving output files...\n");
    if (save_bmp(fb, output_file) == 0) {
        printf("  -> Saved BMP image to: %s\n", output_file);
    } else {
        fprintf(stderr, "Error saving BMP.\n");
    }

    /* Also generate standard PPM image */
    const char *ppm_file = "output.ppm";
    if (save_ppm(fb, ppm_file) == 0) {
        printf("  -> Saved PPM image to: %s\n", ppm_file);
    } else {
        fprintf(stderr, "Error saving PPM.\n");
    }

    /* Print math operation statistics */
    math_ops_print_stats();

    /* Clean up */
    fb_free(fb);
    model_free(model);

    printf("Done! Render completed successfully.\n");
    return EXIT_SUCCESS;
}
