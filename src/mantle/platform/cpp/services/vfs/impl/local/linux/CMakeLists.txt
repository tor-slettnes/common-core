## -*- cmake -*-
#===============================================================================
## @file CMakeLists.txt
## @brief CMake rules to build Common Core components
## @author Tor Slettnes
#===============================================================================

set(TARGET cc_platform_vfs_local_linux)

set(LIB_DEPS
  cc_platform_vfs_local_common
  cc_core_udev
)

set(SOURCES
  vfs-linux-provider.c++
  vfs-linux-volume.c++
  vfs-linux-removable-context.c++
  vfs-providers-linux.c++
)

cc_add_library("${TARGET}"
  PKG_DEPS ${PKG_DEPS}
  LIB_DEPS ${LIB_DEPS}
  SOURCES ${SOURCES}
)
