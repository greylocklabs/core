find_package(Qt6 6.8 REQUIRED COMPONENTS Test)

# Tests marked BUS need a session bus, and run in a private one under dbus-run-session where
# it is installed; without one they skip.
find_program(DBUS_RUN_SESSION dbus-run-session)

function(greylock_add_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE Qt6::Test greylock::core)
    if("BUS" IN_LIST ARGN AND DBUS_RUN_SESSION)
        add_test(NAME ${name} COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:${name}>)
    else()
        add_test(NAME ${name} COMMAND ${name})
    endif()
    # Tests that want a Flatpak say so.
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;DEMO_FLATPAK=0")
endfunction()

greylock_add_test(tst_color)
greylock_add_test(tst_desktop)
greylock_add_test(tst_theme)
greylock_add_test(tst_identity)
greylock_add_test(tst_monthmodel)
greylock_add_test(tst_themelibrary)
greylock_add_test(tst_releasenotes)
# The Demo app's changelog, where an app builds its own in.
qt_add_resources(tst_releasenotes "demo_changelog"
    PREFIX "/demo"
    BASE data
    FILES data/CHANGELOG.md
)
greylock_add_test(tst_releases)
greylock_add_test(tst_updatecheck)
greylock_add_test(tst_paint)
greylock_add_test(tst_upgrade)
greylock_add_test(tst_logfile)
greylock_add_test(tst_issues)
greylock_add_test(tst_problemreport)
if(TARGET greylock::ui)
    greylock_add_test(tst_liveqml)
    target_link_libraries(tst_liveqml PRIVATE greylock::ui)
    greylock_add_test(tst_greylockui)
    target_link_libraries(tst_greylockui PRIVATE greylock::ui greylock_uiplugin)
    greylock_no_private_qt_api(tst_greylockui)
    greylock_add_test(tst_keyengine)
    target_link_libraries(tst_keyengine PRIVATE greylock::ui greylock_uiplugin)
    greylock_add_test(tst_themechoices)
    target_link_libraries(tst_themechoices PRIVATE greylock::ui)
endif()
greylock_add_test(tst_autostart)
greylock_add_test(tst_notifications)
greylock_add_test(tst_singleinstance BUS)
greylock_add_test(tst_startatlogin BUS)
greylock_add_test(tst_trayitem BUS)

# The Demo app's words, core's own among them, where an app keeps its translations. Core's CI
# installs Qt's Linguist tools, so this runs there.
find_package(Qt6 QUIET COMPONENTS LinguistTools)
if(Qt6LinguistTools_FOUND)
    greylock_add_test(tst_translations)
    greylock_add_translations(tst_translations
        SOURCE_TARGETS tst_translations
        DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/translations)
endif()
