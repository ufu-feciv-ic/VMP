cmake_minimum_required(VERSION 3.20)
project(VMP CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Inclui a pasta include/ globalmente para que qualquer arquivo encontre os headers do motor
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Arquivos de implementação do motor de cálculo (reutilizando rotinas_nbr8800 e rotinas_vmp no verificador)
set(MOTOR_SOURCES
    src/geometria.cpp
    src/rotinas_nbr8800.cpp
    src/rotinas_vmp.cpp
    src/verificador.cpp
)

# ============================================================================
# 1. EXECUTÁVEL DE CONSOLE / MEMÓRIA DE CÁLCULO
# ============================================================================
add_executable(vmp_demo
    src/main.cpp
    ${MOTOR_SOURCES}
)

# Gerador das tabelas numéricas do TCC (docs/DADOS_NUMERICOS_E_TABELAS_TCC.md)
add_executable(vmp_tabelas
    src/gerar_tabelas_tcc.cpp
    ${MOTOR_SOURCES}
)

# ============================================================================
# 2. SUÍTE DE TESTES UNITÁRIOS (TDD)
# ============================================================================
enable_testing()

add_executable(vmp_tests
    tests/test_main.cpp
    tests/test_rotinas_nbr8800.cpp
    tests/test_rotinas_vmp.cpp
    tests/test_viga_mista.cpp
    tests/test_calculadora_cargas.cpp
    tests/test_estudo_caso.cpp
    ${MOTOR_SOURCES}
)

target_include_directories(vmp_tests PRIVATE
    tests
)

add_test(NAME AllUnitTests COMMAND vmp_tests)

# ============================================================================
# 3. INTERFACE GRÁFICA INTERATIVA (RAYLIB + DEAR IMGUI)
# ============================================================================
set(GUI_SOURCES
    gui/app_gui.cpp
    gui/third_party/imgui/imgui.cpp
    gui/third_party/imgui/imgui_draw.cpp
    gui/third_party/imgui/imgui_tables.cpp
    gui/third_party/imgui/imgui_widgets.cpp
    gui/third_party/rlImGui/rlImGui.cpp
)

if (EMSCRIPTEN)
    # ------------------------------------------------------------------------
    # 3a. VERSÃO WEB (WebAssembly). Configurar com:
    #     emcmake cmake -S . -B build-web -G Ninja -DCMAKE_BUILD_TYPE=Release
    #     cmake --build build-web --target vmp_web
    # Gera build-web/index.html, index.js, index.wasm e index.data e copia os quatro
    # para web/ na raiz do repositório (pasta a publicar; servir por HTTP).
    # ------------------------------------------------------------------------
    set(RAYLIB_SRC_DIR "C:/raylib/raylib/src" CACHE PATH "Pasta src da raylib (raylib.h e libraylib.web.a)")
    set(RAYLIB_WEB_LIB "${RAYLIB_SRC_DIR}/libraylib.web.a" CACHE FILEPATH "raylib compilada para PLATFORM_WEB")
    set(FONTE_WEB "${CMAKE_CURRENT_SOURCE_DIR}/gui/third_party/imgui/misc/fonts/Roboto-Medium.ttf")

    add_executable(vmp_web ${GUI_SOURCES} ${MOTOR_SOURCES})
    set_target_properties(vmp_web PROPERTIES OUTPUT_NAME "index" SUFFIX ".html")
    target_include_directories(vmp_web PRIVATE
        ${RAYLIB_SRC_DIR}
        gui/third_party/imgui
        gui/third_party/rlImGui
    )
    target_compile_definitions(vmp_web PRIVATE PLATFORM_WEB)
    target_link_libraries(vmp_web PRIVATE ${RAYLIB_WEB_LIB})
    target_link_options(vmp_web PRIVATE
        "-sUSE_GLFW=3"                  # a libraylib.web.a usa o GLFW do Emscripten
        "-sASYNCIFY"                    # permite o laço while (!WindowShouldClose()) no navegador
        "-sALLOW_MEMORY_GROWTH=1"
        "-sSTACK_SIZE=1048576"
        "--preload-file" "${FONTE_WEB}@/fonts/Roboto-Medium.ttf"
        "--shell-file" "${CMAKE_CURRENT_SOURCE_DIR}/gui/web/shell.html"
    )
    set_property(TARGET vmp_web APPEND PROPERTY LINK_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/gui/web/shell.html" "${FONTE_WEB}")

    # Pasta de publicação (equivalente aos index.* versionados do NLtool)
    set(WEB_DEPLOY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/web")
    add_custom_command(TARGET vmp_web POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${WEB_DEPLOY_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE_DIR:vmp_web>/index.html"
            "$<TARGET_FILE_DIR:vmp_web>/index.js"
            "$<TARGET_FILE_DIR:vmp_web>/index.wasm"
            "$<TARGET_FILE_DIR:vmp_web>/index.data"
            "${WEB_DEPLOY_DIR}"
        COMMENT "Copiando index.html/.js/.wasm/.data para web/")

elseif (EXISTS "C:/raylib/raylib/src/raylib.h" OR EXISTS "C:/raylib/w64devkit/include/raylib.h")
    set(RAYLIB_INCLUDE_DIR "C:/raylib/raylib/src")
    if (EXISTS "C:/raylib/raylib/src/libraylib.a")
        set(RAYLIB_LIB "C:/raylib/raylib/src/libraylib.a")
    elseif (EXISTS "C:/raylib/w64devkit/lib/libraylib.a")
        set(RAYLIB_LIB "C:/raylib/w64devkit/lib/libraylib.a")
    endif()

    add_executable(vmp_gui
        ${GUI_SOURCES}
        ${MOTOR_SOURCES}
    )

    target_include_directories(vmp_gui PRIVATE
        ${RAYLIB_INCLUDE_DIR}
        gui/third_party/imgui
        gui/third_party/rlImGui
    )

    target_link_libraries(vmp_gui PRIVATE
        ${RAYLIB_LIB}
        opengl32
        gdi32
        winmm
        "-Wl,--defsym=stat64i32=_stat64i32"
    )
endif()
