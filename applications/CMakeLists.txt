# The Applications, in C++ with Qt (docs/decisions/adr_0010.md). The Browsing Application is added
# here once it exists.

find_package(Qt6 REQUIRED COMPONENTS Core LinguistTools Widgets)
if(BUILD_TESTING)
	find_package(Qt6 REQUIRED COMPONENTS Test)
endif()

add_subdirectory(data_entry)
