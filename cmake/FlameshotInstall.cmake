include(GNUInstallDirs)

set(FLAMESHOT_SIMULATE_PLATFORM "" CACHE STRING
    "Override platform for install rules: Linux, Darwin, Windows. Empty = auto-detect. Used for CI cross-platform manifest verification.")

if(FLAMESHOT_SIMULATE_PLATFORM)
    if(FLAMESHOT_SIMULATE_PLATFORM STREQUAL "Linux")
        set(_FS_IS_LINUX TRUE)
        set(_FS_IS_MACOS FALSE)
        set(_FS_IS_WINDOWS FALSE)
    elseif(FLAMESHOT_SIMULATE_PLATFORM STREQUAL "Darwin")
        set(_FS_IS_LINUX FALSE)
        set(_FS_IS_MACOS TRUE)
        set(_FS_IS_WINDOWS FALSE)
    elseif(FLAMESHOT_SIMULATE_PLATFORM STREQUAL "Windows")
        set(_FS_IS_LINUX FALSE)
        set(_FS_IS_MACOS FALSE)
        set(_FS_IS_WINDOWS TRUE)
    else()
        message(FATAL_ERROR "FLAMESHOT_SIMULATE_PLATFORM must be Linux, Darwin, Windows, or empty")
    endif()
    message(STATUS "FLAMESHOT_SIMULATE_PLATFORM=${FLAMESHOT_SIMULATE_PLATFORM} — overriding platform detection for install rules")
else()
    set(_FS_IS_LINUX FALSE)
    set(_FS_IS_MACOS FALSE)
    set(_FS_IS_WINDOWS FALSE)
    if(UNIX AND NOT APPLE)
        set(_FS_IS_LINUX TRUE)
    elseif(APPLE)
        set(_FS_IS_MACOS TRUE)
    elseif(WIN32)
        set(_FS_IS_WINDOWS TRUE)
    endif()
endif()

set(FLAMESHOT_INSTALL_BINDIR "${CMAKE_INSTALL_BINDIR}")
set(FLAMESHOT_INSTALL_DATAROOTDIR "${CMAKE_INSTALL_DATAROOTDIR}")

set(FLAMESHOT_INSTALL_APPDIR "${FLAMESHOT_INSTALL_DATAROOTDIR}/applications")
set(FLAMESHOT_INSTALL_METAINFODIR "${FLAMESHOT_INSTALL_DATAROOTDIR}/metainfo")
set(FLAMESHOT_INSTALL_ICONDIR "${FLAMESHOT_INSTALL_DATAROOTDIR}/icons/hicolor")
set(FLAMESHOT_INSTALL_TRANSLATIONDIR "${FLAMESHOT_INSTALL_DATAROOTDIR}/flameshot/translations")
set(FLAMESHOT_INSTALL_DBUS_INTERFACESDIR "${FLAMESHOT_INSTALL_DATAROOTDIR}/dbus-1/interfaces")
set(FLAMESHOT_INSTALL_DBUS_SERVICESDIR "${FLAMESHOT_INSTALL_DATAROOTDIR}/dbus-1/services")
set(FLAMESHOT_INSTALL_BASHCOMPLETIONDIR "${FLAMESHOT_INSTALL_DATAROOTDIR}/bash-completion/completions")
set(FLAMESHOT_INSTALL_ZSHCOMPLETIONDIR "${FLAMESHOT_INSTALL_DATAROOTDIR}/zsh/site-functions")
set(FLAMESHOT_INSTALL_FISHCOMPLETIONDIR "${FLAMESHOT_INSTALL_DATAROOTDIR}/fish/vendor_completions.d")
set(FLAMESHOT_INSTALL_MANDIR "${FLAMESHOT_INSTALL_DATAROOTDIR}/man/man1")

if(USE_LAUNCHER_ABSOLUTE_PATH)
    set(FLAMESHOT_LAUNCHER_EXECUTABLE "${CMAKE_INSTALL_FULL_BINDIR}/flameshot")
else()
    set(FLAMESHOT_LAUNCHER_EXECUTABLE "flameshot")
endif()

set(FLAMESHOT_INSTALL_MANIFEST "${CMAKE_BINARY_DIR}/flameshot_install_manifest.txt")

function(flameshot_configure_and_install_data)
    cmake_parse_arguments(ARG "" "SOURCE;DEST_DIR;DEST_PREFIX;FILENAME" "" ${ARGN})

    if(NOT ARG_SOURCE OR NOT ARG_DEST_DIR OR NOT ARG_FILENAME)
        message(FATAL_ERROR "flameshot_configure_and_install_data requires SOURCE, DEST_DIR, and FILENAME")
    endif()

    set(_dest_prefix "${ARG_DEST_PREFIX}")
    if(NOT _dest_prefix)
        set(_dest_prefix "${CMAKE_CURRENT_BINARY_DIR}")
    endif()

    set(_staged "${_dest_prefix}/${ARG_DEST_DIR}/${ARG_FILENAME}")
    get_filename_component(_staged_dir "${_staged}" DIRECTORY)
    file(MAKE_DIRECTORY "${_staged_dir}")

    configure_file("${ARG_SOURCE}" "${_staged}" @ONLY)

    install(FILES "${_staged}" DESTINATION "${ARG_DEST_DIR}")
endfunction()

function(flameshot_install_unix_data)
    if(NOT _FS_IS_LINUX)
        return()
    endif()

    flameshot_configure_and_install_data(
        SOURCE "${CMAKE_SOURCE_DIR}/data/desktopEntry/package/org.flameshot.Flameshot.desktop"
        DEST_DIR "${FLAMESHOT_INSTALL_APPDIR}"
        FILENAME "org.flameshot.Flameshot.desktop"
    )

    flameshot_configure_and_install_data(
        SOURCE "${CMAKE_SOURCE_DIR}/data/appdata/org.flameshot.Flameshot.metainfo.xml"
        DEST_DIR "${FLAMESHOT_INSTALL_METAINFODIR}"
        FILENAME "org.flameshot.Flameshot.metainfo.xml"
    )

    flameshot_configure_and_install_data(
        SOURCE "${CMAKE_SOURCE_DIR}/data/dbus/org.flameshot.Flameshot.service.in"
        DEST_DIR "${FLAMESHOT_INSTALL_DBUS_SERVICESDIR}"
        FILENAME "org.flameshot.Flameshot.service"
    )

    install(FILES "${CMAKE_SOURCE_DIR}/data/dbus/org.flameshot.Flameshot.xml"
            DESTINATION "${FLAMESHOT_INSTALL_DBUS_INTERFACESDIR}")

    install(FILES "${CMAKE_SOURCE_DIR}/data/shell-completion/flameshot.bash"
            DESTINATION "${FLAMESHOT_INSTALL_BASHCOMPLETIONDIR}"
            RENAME "flameshot")

    install(FILES "${CMAKE_SOURCE_DIR}/data/shell-completion/flameshot.zsh"
            DESTINATION "${FLAMESHOT_INSTALL_ZSHCOMPLETIONDIR}"
            RENAME "_flameshot")

    install(FILES "${CMAKE_SOURCE_DIR}/data/shell-completion/flameshot.fish"
            DESTINATION "${FLAMESHOT_INSTALL_FISHCOMPLETIONDIR}")

    install(FILES "${CMAKE_SOURCE_DIR}/data/man/man1/flameshot.1"
            DESTINATION "${FLAMESHOT_INSTALL_MANDIR}")

    install(FILES "${CMAKE_SOURCE_DIR}/data/img/hicolor/48x48/apps/org.flameshot.Flameshot.png"
            DESTINATION "${FLAMESHOT_INSTALL_ICONDIR}/48x48/apps")
    install(FILES "${CMAKE_SOURCE_DIR}/data/img/hicolor/128x128/apps/org.flameshot.Flameshot.png"
            DESTINATION "${FLAMESHOT_INSTALL_ICONDIR}/128x128/apps")
    install(FILES "${CMAKE_SOURCE_DIR}/data/img/hicolor/scalable/apps/org.flameshot.Flameshot.svg"
            DESTINATION "${FLAMESHOT_INSTALL_ICONDIR}/scalable/apps")

    install(FILES "${CMAKE_SOURCE_DIR}/data/img/hicolor/48x48/apps/flameshot.png"
            DESTINATION "${FLAMESHOT_INSTALL_ICONDIR}/48x48/apps")
    install(FILES "${CMAKE_SOURCE_DIR}/data/img/hicolor/128x128/apps/flameshot.png"
            DESTINATION "${FLAMESHOT_INSTALL_ICONDIR}/128x128/apps")
    install(FILES "${CMAKE_SOURCE_DIR}/data/img/hicolor/scalable/apps/flameshot.svg"
            DESTINATION "${FLAMESHOT_INSTALL_ICONDIR}/scalable/apps")
endfunction()

function(flameshot_install_translations QM_FILES)
    if(_FS_IS_LINUX)
        install(FILES ${QM_FILES}
                DESTINATION "${FLAMESHOT_INSTALL_TRANSLATIONDIR}")
    elseif(_FS_IS_MACOS)
        install(FILES ${QM_FILES}
                DESTINATION "${FLAMESHOT_INSTALL_BINDIR}/flameshot.app/Contents/Resources/translations")
    elseif(_FS_IS_WINDOWS)
        install(FILES ${QM_FILES}
                DESTINATION "${FLAMESHOT_INSTALL_BINDIR}/translations")
    endif()
endfunction()

function(flameshot_install_windows_deps)
    if(NOT _FS_IS_WINDOWS)
        return()
    endif()

    if(NOT WIN32)
        message(STATUS "FLAMESHOT_SIMULATE_PLATFORM=Windows: skipping windeployqt (only runs on real Windows)")
        return()
    endif()

    foreach(prefix ${CMAKE_PREFIX_PATH})
        list(APPEND WINDEPLOYQT_SEARCH_PATHS "${prefix}/bin")
    endforeach()
    list(APPEND WINDEPLOYQT_SEARCH_PATHS "$ENV{QTDIR}/bin")

    find_program(WINDEPLOYQT_EXE windeployqt.exe
        PATHS ${WINDEPLOYQT_SEARCH_PATHS}
    )

    if(WINDEPLOYQT_EXE)
        message(STATUS "windeployqt found: ${WINDEPLOYQT_EXE}")

        if(CMAKE_BUILD_TYPE MATCHES Release)
            set(BINARIES_TYPE --release)
        else()
            set(BINARIES_TYPE --debug)
        endif()

        add_custom_command(
                TARGET flameshot
                POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E remove_directory ${CMAKE_BINARY_DIR}/windeployqt_stuff
                COMMAND
                ${WINDEPLOYQT_EXE} ${BINARIES_TYPE} --no-translations --compiler-runtime --no-system-d3d-compiler
                --no-quick-import --dir ${CMAKE_BINARY_DIR}/windeployqt_stuff $<TARGET_FILE:flameshot>
                COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/windeployqt_stuff/translations
                COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_BINARY_DIR}/src/translations
                ${CMAKE_BINARY_DIR}/windeployqt_stuff/translations)

        install(DIRECTORY ${CMAKE_BINARY_DIR}/windeployqt_stuff/ DESTINATION "${FLAMESHOT_INSTALL_BINDIR}")

        string(REGEX REPLACE "\\\\" "/" OPENSSL_ROOT_DIR "$ENV{OPENSSL_ROOT_DIR}")

        if(ENABLE_OPENSSL)
            if(EXISTS ${OPENSSL_ROOT_DIR}/bin)
                install(DIRECTORY ${OPENSSL_ROOT_DIR}/bin/
                        DESTINATION "${FLAMESHOT_INSTALL_BINDIR}"
                        FILES_MATCHING
                        PATTERN "*.dll")
            else()
                message(WARNING "Unable to find OpenSSL dlls.")
            endif()
        endif()
    else()
        message(WARNING "Unable to find executable windeployqt.")
    endif()
endfunction()

function(flameshot_install_macOS_bundle)
    if(NOT _FS_IS_MACOS)
        return()
    endif()

    if(NOT APPLE)
        message(STATUS "FLAMESHOT_SIMULATE_PLATFORM=Darwin: skipping codesign/macdeployqt (only runs on real macOS)")
        return()
    endif()

    set(CODE_SIGN_IDENTITY "" CACHE STRING "Code signing identity (leave empty to skip signing)")
    set(DMG_SIGN_IDENTITY "" CACHE STRING "DMG signing identity (leave empty to skip signing)")

    add_custom_target(create_dmg
        COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/../packaging/macos/create_dmg.sh"
                "${CMAKE_CURRENT_BINARY_DIR}/Flameshot.app"
                "${CMAKE_CURRENT_BINARY_DIR}/Flameshot-${PROJECT_VERSION}.dmg"
                "${CODE_SIGN_IDENTITY}"
                "${DMG_SIGN_IDENTITY}"
        DEPENDS flameshot
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        COMMENT "Creating DMG"
        VERBATIM
    )

    if(CODE_SIGN_IDENTITY AND NOT CODE_SIGN_IDENTITY STREQUAL "")
        add_custom_command(TARGET flameshot POST_BUILD
            COMMAND codesign --force --deep --sign "${CODE_SIGN_IDENTITY}"
                    --options runtime --timestamp "$<TARGET_BUNDLE_DIR:flameshot>"
            COMMENT "Code signing app bundle with ${CODE_SIGN_IDENTITY}"
        )
    else()
        add_custom_command(TARGET flameshot POST_BUILD
            COMMAND codesign --force --deep --sign - "$<TARGET_BUNDLE_DIR:flameshot>"
            COMMENT "Ad hoc code signing app bundle (no identity required)"
        )
    endif()

    find_program(MACDEPLOYQT_EXECUTABLE macdeployqt HINTS ${Qt6_DIR}/../../../bin)

    if(MACDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET flameshot POST_BUILD
            COMMAND ${MACDEPLOYQT_EXECUTABLE} "$<TARGET_BUNDLE_DIR:flameshot>" -verbose=2
            COMMENT "Deploying Qt libraries"
        )

        if(CODE_SIGN_IDENTITY AND NOT CODE_SIGN_IDENTITY STREQUAL "")
            add_custom_command(TARGET flameshot POST_BUILD
                COMMAND codesign --force --deep --sign "${CODE_SIGN_IDENTITY}"
                        --options runtime --timestamp "$<TARGET_BUNDLE_DIR:flameshot>"
                COMMENT "Re-signing app bundle after Qt deployment"
            )
        else()
            add_custom_command(TARGET flameshot POST_BUILD
                COMMAND codesign --force --deep --sign - "$<TARGET_BUNDLE_DIR:flameshot>"
                COMMENT "Re-signing app bundle after Qt deployment (ad hoc)"
            )
        endif()
    else()
        message(WARNING "macdeployqt not found. App may not run on systems without Qt installed.")
    endif()
endfunction()

function(flameshot_generate_install_manifest)
    set(_manifest "${FLAMESHOT_INSTALL_MANIFEST}")

    if(_FS_IS_LINUX)
        set(_platform_label "Linux")
    elseif(_FS_IS_MACOS)
        set(_platform_label "Darwin")
    elseif(_FS_IS_WINDOWS)
        set(_platform_label "Windows")
    else()
        set(_platform_label "${CMAKE_SYSTEM_NAME}")
    endif()

    file(WRITE "${_manifest}" "# Flameshot install manifest - generated by CMake\n")
    file(APPEND "${_manifest}" "# Platform: ${_platform_label}\n")
    file(APPEND "${_manifest}" "# Install prefix: ${CMAKE_INSTALL_PREFIX}\n")
    file(APPEND "${_manifest}" "# Version: ${PROJECT_VERSION}\n\n")

    file(APPEND "${_manifest}" "[binaries]\n")
    if(_FS_IS_MACOS)
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_BINDIR}/flameshot.app\n")
    else()
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_BINDIR}/flameshot\n")
    endif()
    if(_FS_IS_WINDOWS)
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_BINDIR}/flameshot-cli\n")
    endif()
    file(APPEND "${_manifest}" "\n")

    if(_FS_IS_LINUX)
        file(APPEND "${_manifest}" "[desktop-entry]\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_APPDIR}/org.flameshot.Flameshot.desktop\n\n")

        file(APPEND "${_manifest}" "[metainfo]\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_METAINFODIR}/org.flameshot.Flameshot.metainfo.xml\n\n")

        file(APPEND "${_manifest}" "[icons]\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_ICONDIR}/48x48/apps/org.flameshot.Flameshot.png\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_ICONDIR}/128x128/apps/org.flameshot.Flameshot.png\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_ICONDIR}/scalable/apps/org.flameshot.Flameshot.svg\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_ICONDIR}/48x48/apps/flameshot.png\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_ICONDIR}/128x128/apps/flameshot.png\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_ICONDIR}/scalable/apps/flameshot.svg\n\n")

        file(APPEND "${_manifest}" "[translations]\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_TRANSLATIONDIR}/Internationalization_*.qm\n\n")

        file(APPEND "${_manifest}" "[dbus]\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_DBUS_SERVICESDIR}/org.flameshot.Flameshot.service\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_DBUS_INTERFACESDIR}/org.flameshot.Flameshot.xml\n\n")

        file(APPEND "${_manifest}" "[shell-completion]\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_BASHCOMPLETIONDIR}/flameshot\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_ZSHCOMPLETIONDIR}/_flameshot\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_FISHCOMPLETIONDIR}/flameshot.fish\n\n")

        file(APPEND "${_manifest}" "[man]\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_MANDIR}/flameshot.1\n\n")

        file(APPEND "${_manifest}" "[manifest]\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_DATAROOTDIR}/flameshot/flameshot_install_manifest.txt\n\n")
    elseif(_FS_IS_MACOS)
        file(APPEND "${_manifest}" "[translations]\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_BINDIR}/flameshot.app/Contents/Resources/translations/Internationalization_*.qm\n\n")

        file(APPEND "${_manifest}" "[manifest]\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_DATAROOTDIR}/flameshot/flameshot_install_manifest.txt\n\n")
    elseif(_FS_IS_WINDOWS)
        file(APPEND "${_manifest}" "[translations]\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_BINDIR}/translations/Internationalization_*.qm\n\n")

        file(APPEND "${_manifest}" "[manifest]\n")
        file(APPEND "${_manifest}" "${FLAMESHOT_INSTALL_DATAROOTDIR}/flameshot/flameshot_install_manifest.txt\n\n")
    endif()

    install(FILES "${_manifest}" DESTINATION "${FLAMESHOT_INSTALL_DATAROOTDIR}/flameshot")

    add_custom_target(verify_install
        COMMAND "${CMAKE_SOURCE_DIR}/scripts/verify_install.sh"
                --prefix "${CMAKE_INSTALL_PREFIX}"
                --manifest "${_manifest}"
        DEPENDS "${_manifest}"
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
        COMMENT "Verifying installed files against manifest"
    )
endfunction()
