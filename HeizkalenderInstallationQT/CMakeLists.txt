cmake_minimum_required(VERSION 3.24)
set(original_rc "${CMAKE_CURRENT_SOURCE_DIR}/../HeizkalenderInstallation/HeizkalenderInstallation.rc")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${original_rc}")
file(STRINGS "${original_rc}" version_line REGEX "^[ \t]*FILEVERSION ")
if(NOT version_line MATCHES "FILEVERSION +([0-9]+), *([0-9]+), *([0-9]+), *([0-9]+)")
    message(FATAL_ERROR "FILEVERSION im Original-Installer fehlt")
endif()
project(HeizkalenderInstallationQT VERSION "${CMAKE_MATCH_1}.${CMAKE_MATCH_2}.${CMAKE_MATCH_3}.${CMAKE_MATCH_4}" LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Network)
option(HEIZKALENDER_STATIC "Statisches Qt und eingebettete Heizkalenderskripte" OFF)
get_target_property(qt_type Qt6::Core TYPE)
if(HEIZKALENDER_STATIC AND NOT qt_type STREQUAL "STATIC_LIBRARY")
    message(FATAL_ERROR "Statisches Qt erforderlich. Qt6_DIR und VCPKG_TARGET_TRIPLET prüfen.")
endif()
qt_standard_project_setup()
qt_add_executable(HeizkalenderInstallationQT main.cpp ConnectionProfiles.cpp ScriptEngine.cpp WGetEngine.cpp InstallationPlan.cpp InstallationDialog.cpp RoomDialog.cpp)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT HeizkalenderInstallationQT)
target_compile_definitions(HeizkalenderInstallationQT PRIVATE HK_VERSION="${PROJECT_VERSION}"
    HK_VERSION_NUM=${PROJECT_VERSION_MAJOR},${PROJECT_VERSION_MINOR},${PROJECT_VERSION_PATCH},${PROJECT_VERSION_TWEAK})
target_sources(HeizkalenderInstallationQT PRIVATE ConnectionProfiles.h ScriptEngine.h WGetEngine.h InstallationPlan.h InstallationDialog.h)
qt_add_resources(HeizkalenderInstallationQT queries PREFIX "/" FILES SysVars.hsc Programs.hsc Devices.hsc UpdateProgram.hsc TestHeating.hsc TestSwitch.hsc)
target_link_libraries(HeizkalenderInstallationQT PRIVATE Qt6::Widgets Qt6::Network)
if(WIN32)
    target_link_libraries(HeizkalenderInstallationQT PRIVATE crypt32)
endif()
set_target_properties(HeizkalenderInstallationQT PROPERTIES WIN32_EXECUTABLE ON MACOSX_BUNDLE ON)
if(MSVC)
    target_compile_options(HeizkalenderInstallationQT PRIVATE /utf-8 /MP)
endif()

set(resource_dir "${CMAKE_CURRENT_SOURCE_DIR}/../HeizkalenderInstallation/res")
file(GLOB program_templates CONFIGURE_DEPENDS "${resource_dir}/Create_*.hsc")
qt_add_resources(HeizkalenderInstallationQT installer PREFIX "/installer" BASE "${resource_dir}"
    FILES "${resource_dir}/SYSVARS-InitValues.txt" ${program_templates}
          "${resource_dir}/logo.png" "${resource_dir}/HeizkalenderInstallation.ico")

if(WIN32)
    target_sources(HeizkalenderInstallationQT PRIVATE app.rc)
    target_include_directories(HeizkalenderInstallationQT PRIVATE "$<$<COMPILE_LANGUAGE:RC>:${resource_dir}>")
    get_filename_component(script_dir "${CMAKE_CURRENT_SOURCE_DIR}/../Skripte" ABSOLUTE)
    file(GLOB scripts CONFIGURE_DEPENDS "${script_dir}/*.hsc")
    if(qt_type STREQUAL "STATIC_LIBRARY")
        # Qt-Ressourcen unterscheiden Groß- und Kleinschreibung. Der CCU-Name hat ein kleines p.
        set_source_files_properties("${script_dir}/HK-SystemProtokoll sichern.hsc"
            PROPERTIES QT_RESOURCE_ALIAS "HK-Systemprotokoll sichern.hsc")
        qt_add_resources(HeizkalenderInstallationQT scripts PREFIX "/scripts" BASE "${script_dir}" FILES ${scripts})
    else()
        add_custom_command(TARGET HeizkalenderInstallationQT POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${scripts} "$<TARGET_FILE_DIR:HeizkalenderInstallationQT>"
            VERBATIM)
    endif()
    if(qt_type STREQUAL "SHARED_LIBRARY")
        add_custom_command(TARGET HeizkalenderInstallationQT POST_BUILD
            COMMAND "$<TARGET_FILE_DIR:Qt6::Core>/windeployqt.exe" --no-translations
                "$<IF:$<CONFIG:Debug>,--debug,--release>" "$<TARGET_FILE:HeizkalenderInstallationQT>"
            VERBATIM)
    endif()
endif()
