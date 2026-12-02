cmake_minimum_required(VERSION 3.16)
project(reaction_timer CXX)

# 실습과 같은 C++14
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra -Wpedantic)

option(RT_WITH_GPIO "Build the Raspberry Pi hardware backend (needs libgpiod >= 2)" ON)

# 하드웨어와 무관한 로직
add_library(rt_core STATIC
  src/core/debouncer.cc
  src/core/reaction_machine.cc
  src/core/result_log.cc)
target_include_directories(rt_core PUBLIC src)

# PC 시뮬레이션용 입출력
add_library(rt_console STATIC
  src/console/console_button.cc
  src/console/console_display.cc
  src/console/console_leds.cc)
target_link_libraries(rt_console PUBLIC rt_core)

set(RT_APP_LIBS rt_core rt_console)

if(RT_WITH_GPIO)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(GPIOD REQUIRED IMPORTED_TARGET "libgpiod>=2.0")

  # 라즈베리파이 하드웨어 (libgpiod v2)
  add_library(rt_hw STATIC
    src/hw/gpio_lines.cc
    src/hw/gpio_button.cc
    src/hw/gpio_leds.cc
    src/hw/lcd1602.cc)
  target_link_libraries(rt_hw PUBLIC rt_core PkgConfig::GPIOD)
  target_compile_definitions(rt_hw PUBLIC RT_WITH_GPIO=1)
  list(APPEND RT_APP_LIBS rt_hw)

  # 부품별 시험 프로그램
  add_executable(button_test tools/button_test.cc)
  target_link_libraries(button_test PRIVATE rt_hw)
  add_executable(led_test tools/led_test.cc)
  target_link_libraries(led_test PRIVATE rt_hw)
  add_executable(lcd_test tools/lcd_test.cc)
  target_link_libraries(lcd_test PRIVATE rt_hw)
endif()

add_executable(reaction_timer src/main.cc)
target_link_libraries(reaction_timer PRIVATE ${RT_APP_LIBS})
