cmake_minimum_required(VERSION 3.16)
project(NudglingTests CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
option(SANITIZE "Build with address and undefined behaviour sanitizers" ON)

file(GLOB CORE ${CMAKE_CURRENT_SOURCE_DIR}/../src/core/*.cpp)
add_library(core STATIC ${CORE})
target_include_directories(core PUBLIC ../src)
target_compile_options(core PUBLIC -Wall -Wextra -Wshadow)
if(SANITIZE)
  target_compile_options(core PUBLIC -fsanitize=address,undefined -fno-sanitize-recover=undefined)
  target_link_options(core PUBLIC -fsanitize=address,undefined)
endif()

add_executable(nudgling_tests main.cpp test_eyes.cpp test_motion.cpp test_behavior.cpp)
target_link_libraries(nudgling_tests core)

# Renders expressions and animations to files. See scripts/make_images.py.
add_executable(render_frames ../scripts/render_frames.cpp)
target_link_libraries(render_frames core)

add_executable(parity parity.cpp)
target_link_libraries(parity core)

# The firmware's application layer and drivers, on a pretend ESP32 board.
file(GLOB APP ${CMAKE_CURRENT_SOURCE_DIR}/../src/app/*.cpp ${CMAKE_CURRENT_SOURCE_DIR}/../src/drivers/*.cpp)
add_executable(nudgling_app_tests main.cpp test_app.cpp fakes/fake_board.cpp ${APP})
target_include_directories(nudgling_app_tests PRIVATE fakes)
target_compile_definitions(nudgling_app_tests PRIVATE ARDUINO=10800 ARDUINO_ARCH_ESP32)
target_link_libraries(nudgling_app_tests core)

enable_testing()
add_test(NAME core COMMAND nudgling_tests)
add_test(NAME app COMMAND nudgling_app_tests)
