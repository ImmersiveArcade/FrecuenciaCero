cmake_minimum_required(VERSION 3.16)
project(FRECUENCIA_CERO LANGUAGES C CXX)

# C++17 para compatibilidad con toolchains antiguos.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(FC_WINDOWS "Compilar para Windows con MinGW y SDL2 estático" OFF)
option(FC_LEGACY  "Versión Legacy: 640x480, 30 FPS, iluminación reducida, x86" OFF)
set(SDL2_ROOT "" CACHE PATH "Carpeta de SDL2 para MinGW (contiene include/ y lib/)")

file(GLOB_RECURSE FC_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
add_executable(FRECUENCIA_CERO ${FC_SOURCES})
target_include_directories(FRECUENCIA_CERO PRIVATE ${CMAKE_SOURCE_DIR}/src)

if(FC_LEGACY)
  set_target_properties(FRECUENCIA_CERO PROPERTIES OUTPUT_NAME FRECUENCIA_CERO_LEGACY)
  target_compile_definitions(FRECUENCIA_CERO PRIVATE FC_LEGACY=1)
endif()

if(FC_WINDOWS)
  if(SDL2_ROOT STREQUAL "")
    message(FATAL_ERROR "Para FC_WINDOWS indica -DSDL2_ROOT=<carpeta de SDL2 MinGW>")
  endif()
  target_include_directories(FRECUENCIA_CERO PRIVATE ${SDL2_ROOT}/include ${SDL2_ROOT}/include/SDL2)
  target_link_directories(FRECUENCIA_CERO PRIVATE ${SDL2_ROOT}/lib)
  # SDL2main necesita que nuestro main se llame SDL_main (igual que sdl2-config --cflags).
  target_compile_definitions(FRECUENCIA_CERO PRIVATE main=SDL_main)
  # Enlace estático completo: el ejecutable no necesita DLL.
  target_link_libraries(FRECUENCIA_CERO PRIVATE
    mingw32 SDL2main SDL2 m dinput8 dxguid dxerr8 user32 gdi32 winmm imm32
    ole32 oleaut32 shell32 setupapi version uuid)
  target_link_options(FRECUENCIA_CERO PRIVATE -static -static-libgcc -static-libstdc++ -mwindows -s)
  if(FC_LEGACY)
    # Atom N455 (x86, sin SSE3/SSSE3/SSE4). Solo instrucciones del i686 base.
    target_compile_options(FRECUENCIA_CERO PRIVATE -march=i686 -mtune=atom -mfpmath=387 -mno-sse -mno-sse2 -mno-sse3 -mno-ssse3)
  endif()
else()
  find_package(SDL2 REQUIRED)
  target_link_libraries(FRECUENCIA_CERO PRIVATE SDL2::SDL2)
endif()

target_compile_options(FRECUENCIA_CERO PRIVATE -Wall -Wextra -O2)

# Copia de recursos junto al ejecutable.
add_custom_command(TARGET FRECUENCIA_CERO POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:FRECUENCIA_CERO>/assets)
