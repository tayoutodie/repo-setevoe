# Подпроект, представляющий простое взаимодействие "один клиент - сервер"
project(client_server)

add_executable(server
    server.cpp
)

add_executable(client
    client.cpp
)

if (WIN32)
    target_link_libraries(server PRIVATE ws2_32)
    target_link_libraries(client PRIVATE ws2_32)
endif()
