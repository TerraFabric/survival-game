# Included before project(), because that is when CMake reads the toolchain file.
# Uses VCPKG_ROOT if you set it, otherwise the vcpkg that comes with Visual Studio.
if(NOT CMAKE_TOOLCHAIN_FILE)
    set(roots "$ENV{VCPKG_ROOT}")
    file(GLOB bundled "$ENV{ProgramFiles}/Microsoft Visual Studio/*/*/VC/vcpkg")
    foreach(root IN LISTS roots bundled)
        if(EXISTS "${root}/scripts/buildsystems/vcpkg.cmake")
            set(CMAKE_TOOLCHAIN_FILE "${root}/scripts/buildsystems/vcpkg.cmake" CACHE FILEPATH "")
            break()
        endif()
    endforeach()
    if(NOT CMAKE_TOOLCHAIN_FILE)
        message(FATAL_ERROR "vcpkg not found. Install the C++ workload in Visual Studio, or set VCPKG_ROOT.")
    endif()
endif()

set(VCPKG_OVERLAY_TRIPLETS "${CMAKE_CURRENT_LIST_DIR}/triplets" CACHE STRING "")
set(VCPKG_TARGET_TRIPLET x64-windows-game CACHE STRING "")
