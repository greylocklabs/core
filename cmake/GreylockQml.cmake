# greylock_qml_bytecode_only(<module target>...)
#
# Compiles the modules' QML to bytecode alone. The C++ that qmlcachegen otherwise writes for it
# calls Qt's private API, which ties a binary to the one Qt minor version it was built against, so
# a distribution's Qt update would leave the installed package unable to run.
function(greylock_qml_bytecode_only)
    foreach(target IN LISTS ARGN)
        set_property(TARGET ${target} APPEND PROPERTY QT_QMLCACHEGEN_ARGUMENTS --only-bytecode)
        # From Qt 6.12, bytecode comes with code that checks it through Qt's private API too.
        if(Qt6Qml_VERSION VERSION_GREATER_EQUAL 6.12)
            set_property(TARGET ${target} APPEND PROPERTY QT_QMLCACHEGEN_ARGUMENTS --no-aot-validation)
        endif()
    endforeach()
endfunction()

# greylock_no_private_qt_api(<executable target>...)
#
# Adds a test for each executable, no_private_qt_api_<target>, that fails while it uses Qt's
# private API, for the reason above. Skipped where nm is not found.
function(greylock_no_private_qt_api)
    if(NOT CMAKE_NM)
        return()
    endif()
    foreach(target IN LISTS ARGN)
        add_test(NAME no_private_qt_api_${target}
            COMMAND sh "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/private_api_test.sh" "${CMAKE_NM}"
                $<TARGET_FILE:${target}>)
    endforeach()
endfunction()
