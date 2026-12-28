# Runs with every build. Makes a short code from the files that both sides of a network game must agree on.
# Two games can only play together if theirs is the same. Changing how things look doesn't change it.
file(GLOB_RECURSE files RELATIVE "${SOURCE}" "${SOURCE}/game/src/shared/*" "${SOURCE}/game/src/server/*" "${SOURCE}/engine/include/*")
list(SORT files)
set(all "")
foreach(name IN LISTS files)
    # Reading as text makes Windows and Linux line endings count the same.
    file(READ "${SOURCE}/${name}" code)
    string(SHA256 hash "${code}")
    string(APPEND all "${name} ${hash}\n")
endforeach()
string(SHA256 version "${all}")
string(SUBSTRING "${version}" 0 8 version)
file(CONFIGURE OUTPUT "${OUTPUT}" CONTENT "#define GAME_VERSION \"${version}\"\n") # only writes when it is different
