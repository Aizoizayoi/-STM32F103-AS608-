cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME STM32_Fingerprint_password_lock)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME}
        Hardware/fingerprint/as608_drv.h
        Hardware/fingerprint/as608_drv.h
        Hardware/fingerprint/as608_drv.h
        Hardware/fingerprint/as608_cmd.h
        Hardware/fingerprint/as608_usart_drv.h
        Hardware/fingerprint/fingerprint_app.h
        Hardware/ttl2usb/ch340_drv.h
        Hardware/usart_callback.h
        Hardware/usart_callback.c
        Hardware/ttl2usb/ch340_drv.c
        Hardware/fingerprint/as608_drv.c
        Hardware/fingerprint/as608_usart_drv.c
        Hardware/fingerprint/fingerprint_app.c
        Hardware/matrixkey/matrixkey_app.c
        Hardware/matrixkey/matrixkey_app.h
        Hardware/matrixkey/pcf8574_drv.c
        Hardware/matrixkey/pcf8574_drv.h
        Hardware/lockapp/lock_app.c
        Hardware/lockapp/lock_app.h
        Hardware/stm32Flash/stm32flash_drv.c
        Hardware/stm32Flash/stm32flash_drv.h
)

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
        ${CMAKE_SOURCE_DIR}/Hardware
        ${CMAKE_CURRENT_SOURCE_DIR}/Hardware/fingerprint
        ${CMAKE_CURRENT_SOURCE_DIR}/Hardware/ttl2usb
        ${CMAKE_CURRENT_SOURCE_DIR}/Hardware/matrixkey
        ${CMAKE_CURRENT_SOURCE_DIR}/Hardware/lockapp
        ${CMAKE_CURRENT_SOURCE_DIR}/Hardware/stm32Flash
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)
