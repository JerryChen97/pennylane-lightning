cmake_minimum_required(VERSION 3.26)

project(lightning_qubit_catalyst LANGUAGES CXX)

set(LQ_CATALYST_FILES LightningSimulator.cpp CACHE INTERNAL "")
add_library(lightning_qubit_catalyst SHARED ${LQ_CATALYST_FILES})

include(FetchContent)

include("${pennylane_lightning_SOURCE_DIR}/cmake/support_catalyst.cmake")
FindCatalyst(lightning_qubit_catalyst)

target_include_directories(lightning_qubit_catalyst INTERFACE  ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(lightning_qubit_catalyst PUBLIC  lightning_compile_options
                                                       lightning_external_libs
                                                       lightning_qubit_algorithms
                                                       lightning_qubit_measurements
                                                       lightning_qubit_observables
                                                       lightning_catalyst_core
)

set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)
set_target_properties(lightning_qubit_catalyst PROPERTIES BUILD_RPATH "${SCIPY_OPENBLAS32_RUNTIME_LIB_PATH}")

if (WIN32)
    # A DLL only exports the symbols marked for export: export them all, for the device factory
    # that Catalyst looks up by name and for the tests that link the library.
    set_target_properties(lightning_qubit_catalyst PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)

    # The DLL is a runtime artifact, which CMake places in the runtime output directory on Windows.
    # Place it next to the Python module instead, where the wheel and get_c_interface expect it.
    # The generator expression prevents multi-config generators from adding a per-config subdirectory.
    if (CMAKE_LIBRARY_OUTPUT_DIRECTORY)
        set_target_properties(lightning_qubit_catalyst PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_LIBRARY_OUTPUT_DIRECTORY}>")
    endif()
endif()

if (BUILD_TESTS)
    enable_testing()
    add_subdirectory("tests")
endif()
