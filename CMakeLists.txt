cmake_minimum_required(VERSION 3.16)
project(Caelum NONE)

set(CAELUM_PROFILE "generic" CACHE STRING "Kernel profile: generic or i3-4005u")

add_custom_target(kernel
    COMMAND bash "${CMAKE_SOURCE_DIR}/build.sh" "${CAELUM_PROFILE}"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    USES_TERMINAL
)

add_custom_target(runner-tests
    COMMAND bash "${CMAKE_SOURCE_DIR}/tests/diagnostics-status.sh"
    COMMAND bash "${CMAKE_SOURCE_DIR}/tests/gdt-validation.sh"
    COMMAND python3 "${CMAKE_SOURCE_DIR}/tests/runner-regression.py"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    USES_TERMINAL
)

add_custom_target(diagnostics
    COMMAND bash "${CMAKE_SOURCE_DIR}/run.sh" "${CAELUM_PROFILE}"
    DEPENDS kernel runner-tests
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    USES_TERMINAL
)
