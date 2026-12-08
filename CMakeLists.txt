cmake_minimum_required(VERSION 3.16)
project(SecTree VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Network)

add_executable(sectree
    resources/theme.qrc
    src/main.cpp
    src/data/database.cpp
    src/data/sql_loader.cpp
    src/data/node_repository.cpp
    src/services/node_service.cpp
    src/ui/main_window.cpp
    src/crypto/password.cpp
    src/data/user_repository.cpp
    src/services/auth_service.cpp
    src/ui/login_dialog.cpp
    src/utils/text_loader.cpp
    src/services/export_service.cpp
    src/crypto/integrity.cpp
    src/data/audit_repository.cpp
    src/services/audit_service.cpp
)

target_include_directories(sectree PRIVATE src)
target_link_libraries(sectree PRIVATE Qt6::Widgets Qt6::Sql Qt6::Network)

add_custom_target(copy_queries ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/queries"
        "${CMAKE_CURRENT_BINARY_DIR}/queries"
)

add_dependencies(sectree copy_queries)