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

install(TARGETS sectree RUNTIME DESTINATION bin)

install(DIRECTORY queries/ DESTINATION share/sectree/queries)

install(DIRECTORY sql/ DESTINATION share/sectree/sql)

install(FILES packaging/sectree.desktop DESTINATION share/applications)

install(PROGRAMS packaging/sectree-launcher DESTINATION bin)

install(FILES resources/logo.png DESTINATION share/icons/hicolor/256x256/apps RENAME sectree.png)

set(CPACK_GENERATOR "DEB;RPM")
set(CPACK_PACKAGE_NAME "sectree")
set(CPACK_PACKAGE_VERSION "1.0.3")
set(CPACK_PACKAGE_CONTACT "Yulia Ushaneva")
set(CPACK_PACKAGE_VENDOR "SecTree")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Information security knowledge base")

set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)

set(CPACK_DEBIAN_PACKAGE_DEPENDS "libc6, libstdc++6, libgcc-s1, libqt6core6t64 (>= 6.4) | libqt6core6 (>= 6.4), libqt6gui6t64 | libqt6gui6, libqt6network6t64 | libqt6network6, libqt6sql6t64 | libqt6sql6, libqt6widgets6t64 | libqt6widgets6, libqt6sql6-psql, qt6-qpa-plugins, docker-ce | docker.io, openssl")

install(PROGRAMS packaging/sectree-setup DESTINATION bin)

install(PROGRAMS sql/setup_roles.sh DESTINATION share/sectree/sql)

set(CPACK_RPM_PACKAGE_NAME "sectree")
set(CPACK_RPM_PACKAGE_LICENSE "Proprietary")
set(CPACK_RPM_PACKAGE_GROUP "Applications/Utilities")
set(CPACK_RPM_PACKAGE_ARCHITECTURE "x86_64")
set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
set(CPACK_RPM_PACKAGE_AUTOREQ ON)
set(CPACK_RPM_PACKAGE_REQUIRES "openssl")

include(CPack)