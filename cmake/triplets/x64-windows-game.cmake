# How vcpkg builds our libraries.
set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE dynamic)      # same C++ runtime as our own code
set(VCPKG_LIBRARY_LINKAGE static)   # libraries go inside the .exe, no DLLs to ship
set(GLAD_PROFILE core)              # leave out the pre-3.x functions, so glBegin does not compile
