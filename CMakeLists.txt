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

file(GLOB proto_generated
    ../build/account.pb.cc
    ../build/lists.pb.cc
    ../build/login.pb.cc
    ../build/order.pb.cc
    ../build/stock.pb.cc
    ../build/subscription.pb.cc
)

add_executable(latinex_website 
    latinex_website.cpp
    html_util.cpp
    ../datafeed_websocket_client.cpp
    ../db/db_connection.cpp
    ../db/account.cpp
    ../db/inversionista.cpp
    ../db/inversionista_identidad.cpp
    ../db/representante.cpp
    ../latinex_exchange/src/latinex_config.cpp
    ${proto_generated}
    ../latinex_exchange/src/logger.cpp
    activity/account_review.cpp
    activity/list_inbox.cpp
)

target_include_directories(latinex_website PRIVATE
    ${WT_INCLUDE_DIR}
    ../
    ../latinex_exchange/src
    ../../websocketpp
)

target_link_libraries(latinex_website
    ${WT_LIB_DIR}/libwthttp${CMAKE_SHARED_LIBRARY_SUFFIX}
    ${WT_LIB_DIR}/libwt${CMAKE_SHARED_LIBRARY_SUFFIX}
    ${MYSQL_LIB_DIR}/libmysqlcppconn${CMAKE_SHARED_LIBRARY_SUFFIX}
    protobuf::libprotobuf
)

