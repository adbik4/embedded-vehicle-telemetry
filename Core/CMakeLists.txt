add_library(telemetry_app_lib STATIC)

target_include_directories(telemetry_app_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/Inc/App
    ${CMAKE_CURRENT_SOURCE_DIR}/../L76X/Config
    ${CMAKE_CURRENT_SOURCE_DIR}/../L76X/Device
    ${CMAKE_CURRENT_SOURCE_DIR}/../Middlewares/Third_Party/CMSIS/RTOS2/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Middlewares/Third_Party/FreeRTOS/Source/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../Middlewares/ST/STM32_MotionFX_Library/Inc
)

target_link_libraries(telemetry_app_lib PUBLIC
    etl::etl
)

target_sources(telemetry_app_lib PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/App/utilities.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/App/gui.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/App/io.cpp
)

if(NOT UNIT_TEST)
    target_sources(telemetry_app_lib PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Src/App/clock.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/Src/App/COMmands.cpp
    )
endif()

if(TARGET flashdb)
    target_sources(telemetry_app_lib PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Src/storage.cpp
    )
    target_link_libraries(telemetry_app_lib PUBLIC
        flashdb
    )
endif()

if(TARGET stm32cubemx)
    target_link_libraries(telemetry_app_lib PUBLIC stm32cubemx)
endif()

if(TARGET epd_lib)
    target_link_libraries(telemetry_app_lib PUBLIC epd_lib)
endif()

if(TARGET l76x_lib)
    target_link_libraries(telemetry_app_lib PUBLIC l76x_lib)
endif()