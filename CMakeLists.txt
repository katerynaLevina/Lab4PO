cmake_minimum_required(VERSION 3.20)
project(Lab4PO)

set(CMAKE_CXX_STANDARD 17)


add_executable(Server_App Server.cpp)

target_link_libraries(Server_App ws2_32)


add_executable(Client_App Client.cpp)

target_link_libraries(Client_App ws2_32)