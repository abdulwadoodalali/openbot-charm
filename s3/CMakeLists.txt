cmake_minimum_required(VERSION 3.16)
set(ESP_IRIS_BUILD_PROFILE tcp CACHE STRING "Iris transport")
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../upstream/ESP-Iris/components/esp_iris")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
set(CHARM_VERSION "0.4.9")
# Keep the numeric device build for bridge capabilities and OTA.
set(PROJECT_VER "20")
project(iris_watch)
target_compile_definitions(__idf_main PRIVATE CHARM_BUILD="${PROJECT_VER}" CHARM_VERSION="${CHARM_VERSION}")
