# Links the cucumber_cpp libraries and gmock as whole archives into an
# executable that hosts plugins.
#
# Usage:
#   ccr_link_whole_archive(my_executable)
#
# Plugins resolve symbols from the host executable at runtime via dlopen.
# ENABLE_EXPORTS creates the dynamic symbol table, but the linker normally
# strips unreferenced symbols from static libraries. WHOLE_ARCHIVE ensures all
# cucumber_cpp symbols are linked and exported for plugin use.
#
# Windows resolves plugin symbols through the import library of the host,
# so this function does nothing there.
function(ccr_link_whole_archive TARGET_NAME)
    if (WIN32)
        return()
    endif()

    # LINK_LIBRARY_OVERRIDE matches the real target name, not an ALIAS.
    get_target_property(gmock_target GTest::gmock ALIASED_TARGET)
    if (NOT gmock_target)
        set(gmock_target GTest::gmock)
    endif()

    set(libraries
        cucumber_cpp.library
        cucumber_cpp.library.api
        cucumber_cpp.library.engine
        cucumber_cpp.library.support
        cucumber_cpp.library.util
        ${gmock_target}
    )
    list(JOIN libraries "," libraries)

    # LINK_LIBRARY_OVERRIDE (rather than $<LINK_LIBRARY:WHOLE_ARCHIVE,...>)
    # links each library once: cucumber_cpp also links them without a feature,
    # which CMake < 3.30 either rejects or links twice (multiple definitions).
    # For the same reason, do not link these libraries directly into the
    # target: CMake < 3.30 would repeat them on the link line.
    target_link_libraries(${TARGET_NAME} PRIVATE
        cucumber_cpp
    )
    set_property(TARGET ${TARGET_NAME} APPEND PROPERTY
        LINK_LIBRARY_OVERRIDE "WHOLE_ARCHIVE,${libraries}"
    )
endfunction()
