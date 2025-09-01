cmake_minimum_required(VERSION 3.15)
project(pqueue VERSION 1.0.0)
configure_file(version.h.in version.h @ONLY)
message(STATUS "Project version: ${PROJECT_VERSION}")

set(CMAKE_COLOR_MAKEFILE OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_BUILD_TYPE Debug)

enable_testing()

find_package(Qt6 REQUIRED COMPONENTS Core)
qt_standard_project_setup()



add_library(pqueue STATIC
  src/item.h src/item.cpp
  src/disk_queue.h src/disk_queue.cpp
  src/ram_queue.h src/ram_queue.cpp
  src/pqueue.h src/pqueue.cpp
)

set_target_properties(pqueue PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_link_libraries(pqueue PUBLIC Qt::Core)
target_include_directories(pqueue PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<INSTALL_INTERFACE:include>
)

##########################################
add_executable(test_1
  test/inserts.cpp
)
target_link_libraries(test_1 PRIVATE pqueue) 



##########################################
add_executable(print
  test/print.cpp
)
target_link_libraries(print PRIVATE pqueue) 


##########################################
add_executable(append_and_get
  test/append_and_get.cpp
)
target_link_libraries(append_and_get PRIVATE pqueue) 

##########################################
find_package(Qt6 REQUIRED COMPONENTS Test)
add_executable(test_ram_queue
  test/test_ram_queue.cpp
)
target_link_libraries(test_ram_queue PRIVATE pqueue Qt::Test)
add_test(NAME RamQueueTest COMMAND test_ram_queue)

##########################################
add_executable(memory_leak_demo
  test/memory_leak_demo.cpp
)
target_link_libraries(memory_leak_demo PRIVATE pqueue)

##########################################
add_executable(test_pqueue
  test/test_pqueue.cpp
)
target_link_libraries(test_pqueue PRIVATE pqueue Qt::Test)
add_test(NAME PQueueTest COMMAND test_pqueue) 

# Installation and export configuration
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# Install the library
install(TARGETS pqueue
    EXPORT pqueueTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Platform-specific header installation path
# Check target processor (for cross-compilation) or compiler target  
if(TARGET_ARDOS_ARCHITECTURE STREQUAL "ARMv7")
    # For ARM cross-compilation, headers go to usr/include but config should reference include
    set(HEADER_INSTALL_DIR usr/include/pqueue)
    set(CONFIG_INCLUDE_DIR include/pqueue)
    message("headers in usr/include/pqueue, config references include/pqueue")
else()
    # For x86, use standard include dir
    set(HEADER_INSTALL_DIR ${CMAKE_INSTALL_INCLUDEDIR}/pqueue)
    set(CONFIG_INCLUDE_DIR ${CMAKE_INSTALL_INCLUDEDIR}/pqueue)
    message("headers in ${CMAKE_INSTALL_INCLUDEDIR}/pqueue")
endif()

# Install headers
install(FILES
    src/pqueue.h
    src/item.h
    DESTINATION ${HEADER_INSTALL_DIR}
)

# Export targets
install(EXPORT pqueueTargets
    FILE pqueueTargets.cmake
    NAMESPACE pqueue::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/pqueue
)

# Create config file
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/pqueueConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/pqueueConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/pqueue
)

# Create version file
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/pqueueConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

# Install config files
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/pqueueConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/pqueueConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/pqueue
)

