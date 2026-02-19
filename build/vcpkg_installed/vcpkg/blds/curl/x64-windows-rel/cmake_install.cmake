# Install script for directory: E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "E:/hashpassgpu/build/vcpkg_installed/vcpkg/pkgs/curl_x64-windows")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "Release")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "OFF")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/x64-windows-rel/scripts/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/x64-windows-rel/lib/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/x64-windows-rel/docs/examples/cmake_install.cmake")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE FILE PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE FILES "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/x64-windows-rel/curl-config")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/pkgconfig" TYPE FILE FILES "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/x64-windows-rel/libcurl.pc")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include" TYPE DIRECTORY FILES "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/include/curl" FILES_MATCHING REGEX "/[^/]*\\.h$")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  if(EXISTS "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/CURL/CURLTargets.cmake")
    file(DIFFERENT _cmake_export_file_changed FILES
         "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/CURL/CURLTargets.cmake"
         "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/x64-windows-rel/CMakeFiles/Export/8e83d16133499b505bf3986f4f209a65/CURLTargets.cmake")
    if(_cmake_export_file_changed)
      file(GLOB _cmake_old_config_files "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/CURL/CURLTargets-*.cmake")
      if(_cmake_old_config_files)
        string(REPLACE ";" ", " _cmake_old_config_files_text "${_cmake_old_config_files}")
        message(STATUS "Old export file \"$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/CURL/CURLTargets.cmake\" will be replaced.  Removing files [${_cmake_old_config_files_text}].")
        unset(_cmake_old_config_files_text)
        file(REMOVE ${_cmake_old_config_files})
      endif()
      unset(_cmake_old_config_files)
    endif()
    unset(_cmake_export_file_changed)
  endif()
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/CURL" TYPE FILE FILES "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/x64-windows-rel/CMakeFiles/Export/8e83d16133499b505bf3986f4f209a65/CURLTargets.cmake")
  if(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/CURL" TYPE FILE FILES "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/x64-windows-rel/CMakeFiles/Export/8e83d16133499b505bf3986f4f209a65/CURLTargets-release.cmake")
  endif()
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/CURL" TYPE FILE FILES
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/x64-windows-rel/generated/CURLConfigVersion.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/x64-windows-rel/generated/CURLConfig.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindBrotli.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindCares.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindGSS.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindGnuTLS.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindLDAP.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindLibbacktrace.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindLibgsasl.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindLibidn2.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindLibpsl.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindLibrtmp.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindLibssh.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindLibssh2.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindLibuv.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindMbedTLS.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindNGHTTP2.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindNGHTTP3.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindNGTCP2.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindNettle.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindQuiche.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindRustls.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindWolfSSL.cmake"
    "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/CMake/FindZstd.cmake"
    )
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE FILE PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE FILES "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/src/url-8_18_0-c0c48377da.clean/scripts/wcurl")
endif()

string(REPLACE ";" "\n" CMAKE_INSTALL_MANIFEST_CONTENT
       "${CMAKE_INSTALL_MANIFEST_FILES}")
if(CMAKE_INSTALL_LOCAL_ONLY)
  file(WRITE "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/x64-windows-rel/install_local_manifest.txt"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
endif()
if(CMAKE_INSTALL_COMPONENT)
  if(CMAKE_INSTALL_COMPONENT MATCHES "^[a-zA-Z0-9_.+-]+$")
    set(CMAKE_INSTALL_MANIFEST "install_manifest_${CMAKE_INSTALL_COMPONENT}.txt")
  else()
    string(MD5 CMAKE_INST_COMP_HASH "${CMAKE_INSTALL_COMPONENT}")
    set(CMAKE_INSTALL_MANIFEST "install_manifest_${CMAKE_INST_COMP_HASH}.txt")
    unset(CMAKE_INST_COMP_HASH)
  endif()
else()
  set(CMAKE_INSTALL_MANIFEST "install_manifest.txt")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  file(WRITE "E:/hashpassgpu/build/vcpkg_installed/vcpkg/blds/curl/x64-windows-rel/${CMAKE_INSTALL_MANIFEST}"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
endif()
