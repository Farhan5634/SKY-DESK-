cmake_minimum_required(VERSION 3.20)
project(SkyDesk LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 3 COMPONENTS Graphics Window System Audio REQUIRED)
find_package(CURL REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(Threads REQUIRED)

# MariaDB Connector/C (works with MySQL servers). On MSYS2 the header is in include/mariadb/
find_path(MARIADB_INCLUDE_DIR NAMES mysql.h PATH_SUFFIXES mariadb mysql REQUIRED)
find_library(MARIADB_LIB NAMES mariadb libmariadb REQUIRED)

add_executable(skydesk
    src/main.cpp
    src/db/Database.cpp
    src/payment/Easypaisa.cpp
    src/mail/Mailer.cpp
    src/ui/App.cpp
    src/ui/AppScreens.cpp
    src/ui/AppActions.cpp
    src/ui/AppLounge.cpp
    src/ui/AppAdmin.cpp
    src/ui/AppMap.cpp
    src/ui/WindowUtil.cpp
)

target_include_directories(skydesk PRIVATE src ${MARIADB_INCLUDE_DIR})

target_link_libraries(skydesk PRIVATE
    SFML::Graphics SFML::Window SFML::System SFML::Audio
    CURL::libcurl
    nlohmann_json::nlohmann_json
    ${MARIADB_LIB}
    Threads::Threads
)

# GUI program: no command-prompt window opens when it runs (errors are shown in a message box).
if(WIN32)
    target_link_options(skydesk PRIVATE -mwindows)
endif()

# First build after cloning: create config.json from the example (then edit it: passwords!).
if(NOT EXISTS ${CMAKE_SOURCE_DIR}/config.json)
    message(STATUS "config.json not found - creating it from config.example.json. Edit it before running!")
    configure_file(${CMAKE_SOURCE_DIR}/config.example.json ${CMAKE_SOURCE_DIR}/config.json COPYONLY)
endif()

# Copy config.json + assets next to skydesk.exe after EVERY build,
# so editing config.json in the project folder always takes effect.
add_custom_command(TARGET skydesk POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_SOURCE_DIR}/config.json $<TARGET_FILE_DIR:skydesk>/config.json
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:skydesk>/assets
)
