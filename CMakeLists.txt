# For more information about build system see
# https://docs.espressif.com/projects/esp-idf/en/latest/api-guides/build-system.html
# The following five lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)
set(EXTRA_COMPONENT_DIRS "${EXTRA_COMPONENT_DIRS} HARDWARE/OLED")
set(EXTRA_COMPONENT_DIRS "${EXTRA_COMPONENT_DIRS} HARDWARE/AD9954")
set(EXTRA_COMPONENT_DIRS "${EXTRA_COMPONENT_DIRS} HARDWARE/KEY")
set(EXTRA_COMPONENT_DIRS "${EXTRA_COMPONENT_DIRS} HARDWARE/ESPTIMER")
set(EXTRA_COMPONENT_DIRS "${EXTRA_COMPONENT_DIRS} HARDWARE/ADS1115")
set(EXTRA_COMPONENT_DIRS "${EXTRA_COMPONENT_DIRS} HARDWARE/GLUCOSE_DETECTION")
set(EXTRA_COMPONENT_DIRS "${EXTRA_COMPONENT_DIRS} IOT/onenet_mqtt")
set(EXTRA_COMPONENT_DIRS "${EXTRA_COMPONENT_DIRS} IOT/wifi_conn")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(AD99)
