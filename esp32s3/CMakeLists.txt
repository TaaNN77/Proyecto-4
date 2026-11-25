cmake_minimum_required(VERSION 3.16)

# Compilar solamente nuestra aplicacion
# y sus dependencias necesarias.
set(COMPONENTS main)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(proyecto4)