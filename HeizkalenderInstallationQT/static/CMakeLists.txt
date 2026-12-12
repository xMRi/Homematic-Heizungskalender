cmake_minimum_required(VERSION 3.24)
set(CMAKE_CONFIGURATION_TYPES Release CACHE STRING "Visual Studio configurations" FORCE)
project(HeizkalenderInstallationQT LANGUAGES NONE)

# Generate the solution immediately. F7 runs vcpkg and the actual C++ build.
get_filename_component(source_dir "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
file(GLOB sources CONFIGURE_DEPENDS "${source_dir}/*.cpp" "${source_dir}/*.h" "${source_dir}/*.hsc")
add_custom_target(HeizkalenderInstallationQT ALL
    COMMAND "${CMAKE_COMMAND}" -E env "VCPKG_ROOT=${VCPKG_ROOT}" "${CMAKE_COMMAND}" --preset vs-static
    COMMAND "${CMAKE_COMMAND}" -E env "VCPKG_ROOT=${VCPKG_ROOT}" "${CMAKE_COMMAND}" --build --preset vs-static
    WORKING_DIRECTORY "${source_dir}"
    SOURCES ${sources} "${source_dir}/CMakeLists.txt" "${source_dir}/vcpkg.json" "${source_dir}/CMakePresets.json"
    USES_TERMINAL VERBATIM)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT HeizkalenderInstallationQT)
set_target_properties(HeizkalenderInstallationQT PROPERTIES
    VS_DEBUGGER_COMMAND "${CMAKE_BINARY_DIR}/Release/HeizkalenderInstallationQT.exe"
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/Release")
