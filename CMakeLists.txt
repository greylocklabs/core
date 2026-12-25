cmake_minimum_required(VERSION 3.28)

# The greylock::core library the apps link, with the built-in themes compiled in.
# An app adds it with add_subdirectory(core); on its own it builds the library and
# its tests, as core's CI does.
project(greylock LANGUAGES CXX)

if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Network Test)
    qt_standard_project_setup(REQUIRES 6.8)
    option(GREYLOCK_WERROR "Treat compiler warnings as errors" OFF)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-Wall -Wextra -Wpedantic)
        if(GREYLOCK_WERROR)
            add_compile_options(-Werror)
        endif()
    endif()
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Network DBus)
# Global, so the apps' own folders see it too, where Qt walks what their targets link.
find_package(tomlplusplus REQUIRED GLOBAL)

# The app core is built into, set by the app before add_subdirectory(core). On its own,
# core is built for a made-up Demo app, as its tests expect.
if(PROJECT_IS_TOP_LEVEL AND NOT DEFINED GREYLOCK_APP_ID)
    set(GREYLOCK_APP_ID "org.example.Demo")
    set(GREYLOCK_APP_NAME "Demo")
    set(GREYLOCK_APP_DIR "demo")
    set(GREYLOCK_APP_ENV "DEMO")
    set(GREYLOCK_APP_REPO "greylocklabs/demo")
    set(GREYLOCK_APP_DEVEL OFF)
endif()
foreach(value GREYLOCK_APP_ID GREYLOCK_APP_NAME GREYLOCK_APP_DIR GREYLOCK_APP_ENV GREYLOCK_APP_REPO)
    if("${${value}}" STREQUAL "")
        message(FATAL_ERROR "${value} is not set; an app sets GREYLOCK_APP_ID, _NAME, _DIR, _ENV and _REPO before add_subdirectory(core)")
    endif()
endforeach()

add_library(greylock_core STATIC
    cpp/include/greylock/App.h
    cpp/src/App.cpp
    cpp/include/greylock/Autostart.h
    cpp/src/Autostart.cpp
    cpp/include/greylock/Base16.h
    cpp/src/Base16.cpp
    cpp/include/greylock/cli/Paint.h
    cpp/src/cli/Paint.cpp
    cpp/include/greylock/cli/Palette.h
    cpp/src/cli/Palette.cpp
    cpp/include/greylock/cli/UpdateHint.h
    cpp/src/cli/UpdateHint.cpp
    cpp/include/greylock/cli/Upgrade.h
    cpp/src/cli/Upgrade.cpp
    cpp/include/greylock/Color.h
    cpp/src/Color.cpp
    cpp/include/greylock/Desktop.h
    cpp/src/Desktop.cpp
    cpp/include/greylock/Identity.h
    cpp/src/Identity.cpp
    cpp/include/greylock/Issues.h
    cpp/src/Issues.cpp
    cpp/include/greylock/LogFile.h
    cpp/src/LogFile.cpp
    cpp/include/greylock/MonthModel.h
    cpp/src/MonthModel.cpp
    cpp/include/greylock/Notifications.h
    cpp/src/Notifications.cpp
    cpp/include/greylock/ProblemReport.h
    cpp/src/ProblemReport.cpp
    cpp/include/greylock/ReleaseNotes.h
    cpp/src/ReleaseNotes.cpp
    cpp/include/greylock/Releases.h
    cpp/src/Releases.cpp
    cpp/include/greylock/SingleInstance.h
    cpp/src/SingleInstance.cpp
    cpp/include/greylock/StartAtLogin.h
    cpp/src/StartAtLogin.cpp
    cpp/include/greylock/ThemeLibrary.h
    cpp/src/ThemeLibrary.cpp
    cpp/include/greylock/ThemeLoader.h
    cpp/src/ThemeLoader.cpp
    cpp/include/greylock/ThemeSpec.h
    cpp/include/greylock/Translations.h
    cpp/src/Translations.cpp
    cpp/include/greylock/Tray.h
    cpp/src/Tray.cpp
    cpp/include/greylock/UpdateCheck.h
    cpp/src/UpdateCheck.cpp
)
add_library(greylock::core ALIAS greylock_core)
# Required here too, so it holds when an app adds core before setting the standard.
target_compile_features(greylock_core PUBLIC cxx_std_20)
target_include_directories(greylock_core PUBLIC cpp/include)
target_compile_definitions(greylock_core PRIVATE
    GREYLOCK_APP_ID="${GREYLOCK_APP_ID}"
    GREYLOCK_APP_NAME="${GREYLOCK_APP_NAME}"
    GREYLOCK_APP_DIR="${GREYLOCK_APP_DIR}"
    GREYLOCK_APP_ENV="${GREYLOCK_APP_ENV}"
    GREYLOCK_APP_REPO="${GREYLOCK_APP_REPO}"
    GREYLOCK_APP_UBUNTU_DEBS=$<BOOL:${GREYLOCK_APP_UBUNTU_DEBS}>
    GREYLOCK_APP_DEVEL=$<BOOL:${GREYLOCK_APP_DEVEL}>
)
target_link_libraries(greylock_core
    PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Network
        Qt6::DBus
    PRIVATE
        tomlplusplus::tomlplusplus
)

# Built-in themes are compiled in, so an app works uninstalled and a broken install
# can never leave it without its default look.
file(GLOB greylock_themes RELATIVE "${PROJECT_SOURCE_DIR}" CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/themes/*.toml")
qt_add_resources(greylock_core "greylock_themes"
    PREFIX "/greylock"
    BASE "${PROJECT_SOURCE_DIR}"
    FILES ${greylock_themes}
)

include(cmake/GreylockQml.cmake)
include(cmake/GreylockTranslations.cmake)

# greylock::ui, for apps drawn in Qt Quick, apart from greylock::core so a command line built
# on core needs no Qt Quick. It is built where Qt Quick is installed.
find_package(Qt6 6.8 QUIET COMPONENTS Qml Quick)
if(TARGET Qt6::Quick)
    find_package(Qt6 6.8 REQUIRED COMPONENTS QuickControls2)
    add_library(greylock_ui STATIC
        cpp/include/greylock/ui/LiveQml.h
        cpp/src/ui/LiveQml.cpp
    )
    add_library(greylock::ui ALIAS greylock_ui)
    target_compile_features(greylock_ui PUBLIC cxx_std_20)
    target_include_directories(greylock_ui PUBLIC cpp/include)
    # The QML type registration names its C++ types' headers by file name alone.
    target_include_directories(greylock_ui PRIVATE cpp/include/greylock/ui)
    target_link_libraries(greylock_ui PUBLIC greylock::core Qt6::Qml Qt6::Quick Qt6::QuickControls2)
    # Named as the app's own, so a log's categories stay the app's.
    target_compile_definitions(greylock_ui PRIVATE GREYLOCK_APP_DIR="${GREYLOCK_APP_DIR}")
    # Greylock.Ui shows MonthModel as a foreign type, which its registrar can describe only from
    # greylock::core's metatypes.
    qt_extract_metatypes(greylock_core)

    # Greylock.Ui, the QML components and Theme singleton the apps share. An app's own module
    # lists it under IMPORTS, so its files see these types without importing it themselves.
    qt_add_qml_module(greylock_ui
        URI Greylock.Ui
        VERSION 1.0
        # qmllint and qmlls expect the output path to mirror the module URI.
        OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Greylock/Ui
        # Theme exposes QColor properties; older qmllint only maps them to QML's color type
        # when QtQuick is a declared dependency.
        DEPENDENCIES QtQuick
        SOURCES
            cpp/include/greylock/ui/KeyEngine.h
            cpp/src/ui/KeyEngine.cpp
            cpp/include/greylock/ui/MonthModelForeign.h
            cpp/include/greylock/ui/Theme.h
            cpp/src/ui/Theme.cpp
            cpp/include/greylock/ui/Themes.h
            cpp/src/ui/Themes.cpp
        QML_FILES
            ui/Badge.qml
            ui/CheckBox.qml
            ui/CloseButton.qml
            ui/DangerButton.qml
            ui/DatePicker.qml
            ui/Dropdown.qml
            ui/Field.qml
            ui/FormRow.qml
            ui/Glyph.qml
            ui/IconButton.qml
            ui/KeyCap.qml
            ui/LazyPopup.qml
            ui/Logo.qml
            ui/MenuCard.qml
            ui/MenuEntry.qml
            ui/PickerButton.qml
            ui/PillButton.qml
            ui/ResizeFrame.qml
            ui/Scrim.qml
            ui/SoftShadow.qml
            ui/StickerButton.qml
            ui/SuggestionPopup.qml
            ui/SwitcherRow.qml
            ui/ThemeEditor.qml
            ui/Tip.qml
            ui/Toggle.qml
            ui/UpdateDialog.qml
            ui/WhichKey.qml
            ui/WindowControls.qml
    )
    greylock_qml_bytecode_only(greylock_ui)
    # The bundled fonts the default theme names, so it looks the same everywhere.
    qt_add_resources(greylock_ui "greylock_fonts"
        PREFIX "/greylock"
        BASE "${PROJECT_SOURCE_DIR}"
        FILES fonts/Nunito-Variable.ttf fonts/Fraunces-Variable.ttf
    )
endif()

option(GREYLOCK_BUILD_TESTS "Build core's tests" ${PROJECT_IS_TOP_LEVEL})
if(GREYLOCK_BUILD_TESTS)
    enable_testing()
    add_subdirectory(cpp/tests)
endif()
