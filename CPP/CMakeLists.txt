cmake_minimum_required(VERSION 3.14)
project(QRCodeCreator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include FetchContent for downloading dependencies
include(FetchContent)

# Fetch QR Code Generator library from GitHub
FetchContent_Declare(
    qrcodegen
    GIT_REPOSITORY https://github.com/nayuki/QR-Code-generator.git
    GIT_TAG master
)
FetchContent_MakeAvailable(qrcodegen)

# Fetch stb libraries for image handling
FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG master
)
FetchContent_MakeAvailable(stb)

# Create library from qrcodegen
add_library(qrcodegen_lib STATIC
    ${qrcodegen_SOURCE_DIR}/cpp/qrcodegen.cpp
)
target_include_directories(qrcodegen_lib PUBLIC ${qrcodegen_SOURCE_DIR}/cpp)

# Create the executable
add_executable(qr_creator src/main.cpp)

# Link dependencies
target_link_libraries(qr_creator PRIVATE qrcodegen_lib)

# Include directories for stb and qrcodegen
target_include_directories(qr_creator PRIVATE 
    ${stb_SOURCE_DIR}
    ${qrcodegen_SOURCE_DIR}/cpp
)

# Set output directory
set_target_properties(qr_creator PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# Installation rules
install(TARGETS qr_creator
    RUNTIME DESTINATION bin
)

# Print build information
message(STATUS "QR Code Creator will be built to: ${CMAKE_BINARY_DIR}/bin")
