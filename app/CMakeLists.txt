cmake_minimum_required(VERSION 3.20.0)

list(APPEND BOARD_ROOT ${CMAKE_CURRENT_SOURCE_DIR})     #Added by gopi, for using the custom board (our_board).   
find_package(Zephyr REQUIRED)

project(my_zephyr_app)

target_sources(app PRIVATE src/main.cpp)
target_sources_ifdef(CONFIG_SHELL app PRIVATE src/sensorroot_shell.c)


add_subdirectory(boards/my_own_board)       #to add the board_init to the app
add_subdirectory(drivers/our_driver)   #to add the driver_init to the app
