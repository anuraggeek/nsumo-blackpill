cmake_minimum_required(VERSION 3.10)
project(nsumo_sim VERSION 1.0 LANGUAGES C CXX)

# Simulator for the Black Pill Nsumo (2 motors, 3x VL53L0X, 4x line sensors).
# Builds the real application layer (../Src/app) on the PC and replaces the
# drivers with simulated ones (controller/sim_drivers) that talk to Bots2D.

set(BOTS2D_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../external/bots2d)
set(FIRMWARE_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../Src)

if(NOT EXISTS ${BOTS2D_DIR}/external/glfw/CMakeLists.txt)
    message(FATAL_ERROR "Bots2D submodules are missing. Run: make sim-deps (see docs/simulator.md)")
endif()

set(SIM_ASSETS
    ${BOTS2D_DIR}/assets/objects/shapes/RectObject.cpp
    ${BOTS2D_DIR}/assets/objects/shapes/QuadObject.cpp
    ${BOTS2D_DIR}/assets/objects/shapes/CircleObject.cpp
    ${BOTS2D_DIR}/assets/objects/shapes/LineObject.cpp
    ${BOTS2D_DIR}/assets/objects/actuators/WheelMotor.cpp
    ${BOTS2D_DIR}/assets/objects/bodies/SimpleBotBody.cpp
    ${BOTS2D_DIR}/assets/objects/robots/BaseBot.cpp
    ${BOTS2D_DIR}/assets/objects/robots/Sumobot.cpp
    ${BOTS2D_DIR}/assets/objects/sensors/RangeSensorObject.cpp
    ${BOTS2D_DIR}/assets/objects/sensors/LineDetectorObject.cpp
    ${BOTS2D_DIR}/assets/objects/playgrounds/Dohyo.cpp
)

# The application layer is compiled unchanged from the firmware
set(FIRMWARE_APP
    ${FIRMWARE_SRC_DIR}/app/drive.c
    ${FIRMWARE_SRC_DIR}/app/line.c
    ${FIRMWARE_SRC_DIR}/app/enemy.c
    ${FIRMWARE_SRC_DIR}/app/input_history.c
    ${FIRMWARE_SRC_DIR}/app/state_retreat.c
    ${FIRMWARE_SRC_DIR}/app/state_machine.c
)

# Simulated replacements for Src/drivers and Src/common/assert_handler.c
# Hardware-independent helpers shared with the firmware
set(FIRMWARE_COMMON
    ${FIRMWARE_SRC_DIR}/common/ring_buffer.c
)

set(SIM_CONTROLLER
    controller/sim_main.c
    controller/NsumoMicrocontroller.cpp
    controller/sim_drivers/tb6612fng.c
    controller/sim_drivers/adc.c
    controller/sim_drivers/vl53l0x.c
    controller/sim_drivers/ir_remote.c
    controller/sim_drivers/assert_handler.c
)

add_executable(nsumo_sim
    main.cpp
    NsumoApp.cpp
    scenes/NsumoScene.cpp
    ${SIM_ASSETS}
    ${FIRMWARE_APP}
    ${FIRMWARE_COMMON}
    ${SIM_CONTROLLER}
)

target_include_directories(nsumo_sim PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/scenes
    ${FIRMWARE_SRC_DIR}
    ${FIRMWARE_SRC_DIR}/app
    ${FIRMWARE_SRC_DIR}/common
    ${FIRMWARE_SRC_DIR}/drivers
    ${BOTS2D_DIR}/assets/objects
    ${BOTS2D_DIR}/src/core
    ${BOTS2D_DIR}/src/renderer
    ${BOTS2D_DIR}/src/transforms
    ${BOTS2D_DIR}/src/scene
    ${BOTS2D_DIR}/src/physics
    ${BOTS2D_DIR}/src/controllers
    ${BOTS2D_DIR}/src/controllers/components
    ${BOTS2D_DIR}/external/glm
)

# Build Bots2D (and Box2D, GLFW, ImGui) as a static library
add_subdirectory(${BOTS2D_DIR} bots2d)
target_link_libraries(nsumo_sim PRIVATE bots2d)

set_target_properties(nsumo_sim PROPERTIES
    C_STANDARD 11
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

if(NOT MSVC)
    target_compile_options(nsumo_sim PRIVATE -Wall -Wextra)
    # Bots2D is built with -Werror; newer compilers warn about its older code
    target_compile_options(bots2d PRIVATE -Wno-error)
endif()

if(MINGW)
    # One self-contained .exe: no MinGW runtime DLLs needed next to it
    target_link_options(nsumo_sim PRIVATE -static)
endif()

# Bots2D looks for "../assets/" relative to where the program is started,
# so put its textures next to the bin/ folder that holds the executable.
file(COPY ${BOTS2D_DIR}/assets/textures DESTINATION ${CMAKE_BINARY_DIR}/assets)
