# Overlay of vcpkg's built-in x64-windows triplet (spec 030-02 Assumption 5), used only when the
# postgres database backend is selected (root CMakeLists.txt sets VCPKG_OVERLAY_TRIPLETS).
# Same settings as the built-in triplet, except that libpqxx and libpq link statically: the
# libpqxx DLL exports std::string_view members (pqxx::zview derives from it), which clash with
# the same inline members in our own libraries at link time (KI-065, LNK2005).
set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE dynamic)
set(VCPKG_PROVIDED_FORTRAN ON)

if(PORT MATCHES "^(libpqxx|libpq)$")
  set(VCPKG_LIBRARY_LINKAGE static)
endif()
