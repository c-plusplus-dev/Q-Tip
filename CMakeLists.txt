cmake_minimum_required(VERSION 4.0)

project(QTip
    VERSION 0.2.0
    LANGUAGES CXX
)

if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(QTIP_INSTALL_DEFAULT OFF)
else()
    set(QTIP_INSTALL_DEFAULT ON)
endif()

option(QTIP_INSTALL "Generate Q-Tip install and package-export rules" ${QTIP_INSTALL_DEFAULT})

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    # QTip and its SDL dependencies are explicitly configured as static below.
    # Do not force BUILD_SHARED_LIBS globally for the consuming project.

    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)

    set(SDLTTF_VENDORED ON CACHE BOOL "" FORCE)
    set(SDLTTF_SAMPLES OFF CACHE BOOL "" FORCE)

    set(SDLIMAGE_VENDORED ON CACHE BOOL "" FORCE)
    set(SDLIMAGE_SAMPLES OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_TESTS OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG main
        GIT_SUBMODULES_RECURSE TRUE
    )

    FetchContent_Declare(
        SDL3_ttf
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
        GIT_TAG main
        GIT_SUBMODULES_RECURSE TRUE
    )

    FetchContent_Declare(
        SDL3_image
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
        GIT_TAG main
        GIT_SUBMODULES_RECURSE TRUE
    )

    FetchContent_MakeAvailable(SDL3)

    if(NOT TARGET SDL3::Headers OR NOT TARGET SDL3::SDL3)
        message(FATAL_ERROR "SDL3 targets were not created correctly")
    endif()

    FetchContent_MakeAvailable(SDL3_ttf)

    set(SDLIMAGE_AVIF OFF CACHE BOOL "Disable AVIF support on iOS" FORCE)
    FetchContent_MakeAvailable(SDL3_image)
else()
    find_package(SDL3 REQUIRED)
    find_package(SDL3_ttf REQUIRED)
    find_package(SDL3_image REQUIRED)
endif()

include(GNUInstallDirs)

add_library(QTip STATIC
        include/Q-Tip/QTip.h
        include/Q-Tip/Config.h
        src/Window/Window.cpp
        include/Q-Tip/Window/Window.h
        src/Window/Input.cpp
        include/Q-Tip/Window/Input.h
        src/Graphics/Renderer.cpp
        include/Q-Tip/Graphics/Renderer.h
        include/Q-Tip/Graphics/Color.h
        include/Q-Tip/Graphics/Shapes/Rect.h
        src/Graphics/Font.cpp
        include/Q-Tip/Graphics/Font.h
        include/Q-Tip/Graphics/Texture.h
        src/Graphics/Texture.cpp
        include/Q-Tip/Graphics/Shapes/Circle.h
        include/Q-Tip/Math/Point.h
        include/Q-Tip/Graphics/Shapes/Triangle.h
        include/Q-Tip/Graphics/Shapes/Polygon.h
        include/Q-Tip/Clock.h
        src/Clock.cpp
        src/Graphics/Color.cpp
        src/Graphics/Shapes/Rect.cpp
        include/Q-Tip/Types/Lazy.h
        src/Graphics/RenderTexture.cpp
        include/Q-Tip/Graphics/RenderTexture.h
        include/Q-Tip/Mods/Moddable.h
        include/Q-Tip/Mods/Mod.h
        src/Mods/ModLoader/ModLoader.cpp
        include/Q-Tip/Mods/ModLoader/ModLoader.h
        include/Q-Tip/Mods/ModLoader/ModLoader.tpp
        include/Q-Tip/Logger/Log.h
        include/Q-Tip/Events/Event.h
        include/Q-Tip/Events/EventType.h
        src/include/Q-TipHelpers.h
        src/QTipRuntime.cpp
        include/Q-Tip/QTipRuntime.h
        src/include/stdHelpers.h
        src/Logger/Log.cpp
        src/Graphics/GPU/FragmentShader.cpp
        include/Q-Tip/Graphics/GPU/FragmentShader.h
        include/Q-Tip/Gamepad.h
        include/Q-Tip/QTipMain.h
)

add_library(QTip::QTip ALIAS QTip)

target_include_directories(QTip
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

target_link_libraries(QTip
    PRIVATE
        SDL3::SDL3
        SDL3_ttf::SDL3_ttf
        SDL3_image::SDL3_image

    PUBLIC
        SDL3::Headers
)

add_library(QTipGamepad STATIC
        src/Gamepad/Gamepad.cpp
        include/Q-Tip/Gamepad/Gamepad.h
        src/Gamepad/GamepadManager.cpp
        include/Q-Tip/Gamepad/GamepadManager.h
)

add_library(QTip::Gamepad ALIAS QTipGamepad)

set_target_properties(QTipGamepad PROPERTIES
    EXPORT_NAME Gamepad
)

target_include_directories(QTipGamepad
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(QTipGamepad
    PUBLIC
        QTip::QTip
)

if(QTIP_INSTALL)
    include(CMakePackageConfigHelpers)

    configure_package_config_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/QTipConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/QTipConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QTip
    )

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/QTipConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    install(
        FILES
            ${CMAKE_CURRENT_BINARY_DIR}/QTipConfig.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/QTipConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QTip
    )

    option(QTIP_BUILD_EXAMPLES "Build Q-Tip examples" ON)

    if(QTIP_BUILD_EXAMPLES)
        add_executable(QTipExample
            examples/all_feature_test.cpp
        )

        target_include_directories(QTipExample
            PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/src
        )

        target_link_libraries(QTipExample
            PRIVATE
                QTip::QTip
        )

        add_executable(QTipShapeTest
            examples/shapetest.cpp
        )

        target_include_directories(QTipShapeTest
            PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/src
        )

        target_link_libraries(QTipShapeTest
            PRIVATE
                QTip::QTip
        )
    endif()

    install(
        TARGETS QTip QTipGamepad
        EXPORT QTipTargets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

    install(
        DIRECTORY include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    install(
        EXPORT QTipTargets
        FILE QTipTargets.cmake
        NAMESPACE QTip::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QTip
    )
else()
    if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
        add_executable(QTipIOSExample
            examples/ios/test.cpp
        )

        set_target_properties(QTipIOSExample PROPERTIES
            MACOSX_BUNDLE TRUE
            MACOSX_BUNDLE_GUI_IDENTIFIER
                "io.github.c-plusplus-dev.qtip.ios-example"
            XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER
                "io.github.c-plusplus-dev.qtip.ios-example"
        )

        target_link_libraries(QTipIOSExample PRIVATE
            QTip::QTip
        )
    endif()
endif()
