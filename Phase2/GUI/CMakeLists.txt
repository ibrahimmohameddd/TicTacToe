cmake_minimum_required(VERSION 3.16)
project(TicTacToeGUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOGEN_PARALLEL 1)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(Qt6 QUIET COMPONENTS Multimedia)

# Compile resources.qrc into a binary .rcc bundle (avoids a massive ~600MB generated C++ array).
set(RCC_OUTPUT "${CMAKE_BINARY_DIR}/resources.rcc")
add_custom_command(
    OUTPUT "${RCC_OUTPUT}"
    COMMAND "$<TARGET_FILE:Qt6::rcc>" --binary --no-compress
            "${CMAKE_CURRENT_SOURCE_DIR}/resources.qrc"
            -o "${RCC_OUTPUT}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/resources.qrc"
    COMMENT "Building binary Qt resource bundle resources.rcc"
    VERBATIM
)
add_custom_target(TicTacToeResources ALL DEPENDS "${RCC_OUTPUT}")

set(SOURCES
    main.cpp
    MainWindow.h
    MainWindow.cpp
    GameInfo.h
    GameSession.h
    GameSession.cpp
    ScoreTracker.h
    ScoreTracker.cpp
    AssetLoader.h
    AssetLoader.cpp
    SoundManager.h
    SoundManager.cpp
    WoodenWidgets.h
    WoodenWidgets.cpp
    CoverPageWidget.h
    CoverPageWidget.cpp
    GameCardWidget.h
    GameCardWidget.cpp
    HomeWidget.h
    HomeWidget.cpp
    GameDrawerOverlay.h
    GameDrawerOverlay.cpp
    GameBoardWidget.h
    GameBoardWidget.cpp
    SettingsDialog.h
    SettingsDialog.cpp
    ../games/XO_Game.cpp
    ../games/SUS_Game.cpp
    ../games/FourInRow_Game.cpp
    ../games/5x5.cpp
    ../games/word.cpp
    ../games/Misere_TicTacToe.cpp
    ../games/Diamond_TicTacToe.cpp
    ../games/FourByFour_Game.cpp
    ../games/Pyramid_Game.cpp
    ../games/Numerical_Game.cpp
    ../games/Obstacles_Game.cpp
    ../games/memory.cpp
)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/../games/words.txt"
    "${CMAKE_BINARY_DIR}/words.txt"
    COPYONLY
)

add_executable(TicTacToeCollection WIN32 ${SOURCES})
add_dependencies(TicTacToeCollection TicTacToeResources)

target_include_directories(TicTacToeCollection PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/../games"
    "${CMAKE_CURRENT_SOURCE_DIR}/../games/undo"
)

target_link_libraries(TicTacToeCollection PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)

if(Qt6Multimedia_FOUND)
    target_link_libraries(TicTacToeCollection PRIVATE Qt6::Multimedia)
    target_compile_definitions(TicTacToeCollection PRIVATE HAVE_QT_MULTIMEDIA=1)
elseif(WIN32)
    target_link_libraries(TicTacToeCollection PRIVATE
        mfplat
        mfreadwrite
        mfuuid
        xaudio2_9
        ole32
        shlwapi
    )
endif()

if(WIN32)
    target_link_libraries(TicTacToeCollection PRIVATE
        windowscodecs
        ole32
        shlwapi
    )
endif()

if(MINGW)
    target_link_options(TicTacToeCollection PRIVATE -mwindows)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(TicTacToeCollection PRIVATE -Wall -Wextra)
endif()
