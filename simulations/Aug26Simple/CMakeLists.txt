cmake_minimum_required(VERSION 3.16)
project(radsimple)
find_package(Geant4 REQUIRED ui_all vis_all)     # vis_all: the geometry viewer
include(${Geant4_USE_FILE})
add_executable(radsimple radsimple.cc)
target_link_libraries(radsimple ${Geant4_LIBRARIES})
# Macros are copied next to the binary so ./radsimple finds macros/vis.mac.
file(GLOB MACROS ${PROJECT_SOURCE_DIR}/macros/*.mac)
file(COPY ${MACROS} DESTINATION ${PROJECT_BINARY_DIR}/macros)
