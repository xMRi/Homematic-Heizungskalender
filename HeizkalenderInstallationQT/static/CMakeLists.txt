cmake_minimum_required(VERSION 3.24)
set(CMAKE_CONFIGURATION_TYPES "Release;Debug" CACHE STRING "Visual Studio configurations" FORCE)
project(HeizkalenderInstallationQT LANGUAGES NONE)

# Both Visual Studio entry points use the same prepared Qt installation.
get_filename_component(source_dir "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
file(GLOB sources CONFIGURE_DEPENDS "${source_dir}/*.cpp" "${source_dir}/*.h" "${source_dir}/*.hsc")
add_custom_target(HeizkalenderInstallationQT ALL
    COMMAND "${CMAKE_COMMAND}" -E env "VCPKG_ROOT=${VCPKG_ROOT}" cmd.exe /d /c VisualStudio.cmd --build "$<CONFIG>Static"
    WORKING_DIRECTORY "${source_dir}"
    SOURCES ${sources} "${source_dir}/CMakeLists.txt" "${source_dir}/vcpkg.json" "${source_dir}/CMakePresets.json"
    USES_TERMINAL VERBATIM)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT HeizkalenderInstallationQT)
set_target_properties(HeizkalenderInstallationQT PROPERTIES
    VS_DEBUGGER_COMMAND "${CMAKE_BINARY_DIR}/$<CONFIG>/HeizkalenderInstallationQT.exe"
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>")
