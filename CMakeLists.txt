cmake_minimum_required(VERSION 3.2)
set(CMAKE_CXX_STANDARD 17)

project(latinex_website)

set(DEV_DIR /home/jmjatlanta/Development/cpp)
set(WT_DIR ${DEV_DIR}/wt_install)
set(WT_INCLUDE_DIR ${WT_DIR}/include)
set(WT_LIB_DIR ${WT_DIR}/lib)
set(MYSQL_LIB_DIR /usr/lib/x86_64-linux-gnu)

find_package( Boost 1.62 REQUIRED)
find_package( Protobuf 1.0 REQUIRED)

add_executable(latinex_website 
    latinex_website.cpp
    html_util.cpp
    ../latinex_datafeed/datafeed_websocket_client.cpp
    ../latinex_datafeed/db/db_connection.cpp
    ../latinex_datafeed/db/account.cpp
    ../latinex_datafeed/db/inversionista.cpp
    ../latinex_datafeed/db/inversionista_identidad.cpp
    ../latinex_datafeed/db/representante.cpp
    ../latinex_datafeed/build/stock.pb.cc
    ../latinex_datafeed/build/lists.pb.cc
    ../latinex_datafeed/build/login.pb.cc
    ../latinex_datafeed/build/account.pb.cc
    ../latinex_datafeed/latinex_exchange/src/logger.cpp
)

target_include_directories(latinex_website PRIVATE
    ${WT_INCLUDE_DIR}
    ../latinex_datafeed
    ../latinex_datafeed/latinex_exchange/src
    ../websocketpp
)

target_link_libraries(latinex_website
    ${WT_LIB_DIR}/libwthttp${CMAKE_SHARED_LIBRARY_SUFFIX}
    ${WT_LIB_DIR}/libwt${CMAKE_SHARED_LIBRARY_SUFFIX}
    ${MYSQL_LIB_DIR}/libmysqlcppconn${CMAKE_SHARED_LIBRARY_SUFFIX}
    protobuf::libprotobuf
)

