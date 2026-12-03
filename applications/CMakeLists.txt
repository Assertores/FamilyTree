# The Applications, in C++ with Qt (docs/decisions/adr_0010.md).

find_package(Qt6 REQUIRED COMPONENTS Concurrent Core LinguistTools Multimedia Widgets)
if(BUILD_TESTING)
	find_package(Qt6 REQUIRED COMPONENTS Test)
endif()

add_subdirectory(browsing)
add_subdirectory(data_entry)
