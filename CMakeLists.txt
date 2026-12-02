cmake_minimum_required(VERSION 3.16)
project(reaction_timer CXX)

# Same language level as the lab code (clang++ -std=c++14).
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra -Wpedantic)

option(RT_WITH_GPIO "Build the Raspberry Pi hardware backend (needs libgpiod >= 2)" ON)

# ---------------------------------------------------------------------------
# core: pure logic, no hardware -- builds and tests on any PC
# ---------------------------------------------------------------------------
add_library(rt_core STATIC
  src/core/debouncer.cc
  src/core/reaction_machine.cc
  src/core/result_log.cc)
target_include_directories(rt_core PUBLIC src)

# Console stand-ins (keyboard + terminal) so the program runs without a Pi.
add_library(rt_console STATIC
  src/console/console_button.cc
  src/console/console_display.cc
  src/console/console_leds.cc)
target_link_libraries(rt_console PUBLIC rt_core)

set(RT_APP_LIBS rt_core rt_console)

# ---------------------------------------------------------------------------
# hw: libgpiod v2 backend (button edge events, LEDs, HD44780 LCD)
# ---------------------------------------------------------------------------
if(RT_WITH_GPIO)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(GPIOD REQUIRED IMPORTED_TARGET "libgpiod>=2.0")

  add_library(rt_hw STATIC
    src/hw/gpio_lines.cc
    src/hw/gpio_button.cc
    src/hw/gpio_leds.cc
    src/hw/lcd1602.cc)
  target_link_libraries(rt_hw PUBLIC rt_core PkgConfig::GPIOD)
  target_compile_definitions(rt_hw PUBLIC RT_WITH_GPIO=1)
  list(APPEND RT_APP_LIBS rt_hw)

  # Step-by-step hardware checks (mid-term report: test button and display
  # separately before joining them).
  add_executable(button_test tools/button_test.cc)
  target_link_libraries(button_test PRIVATE rt_hw)
  add_executable(led_test tools/led_test.cc)
  target_link_libraries(led_test PRIVATE rt_hw)
  add_executable(lcd_test tools/lcd_test.cc)
  target_link_libraries(lcd_test PRIVATE rt_hw)
endif()

add_executable(reaction_timer src/main.cc)
target_link_libraries(reaction_timer PRIVATE ${RT_APP_LIBS})
