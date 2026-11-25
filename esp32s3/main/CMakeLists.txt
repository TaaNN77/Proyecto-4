idf_component_register(
    SRCS
        "main.c"
        "math_ops.c"
        "model.c"
        "renderer.c"
        "fixed_point.S"
        "oled.c"

    INCLUDE_DIRS "."

    REQUIRES esp_driver_i2c
)