# po3_OxygenMeter2.dll on alandtse's CommonLibSSE-NG (Skyrim 1.6.1170 and 1.7.x, SE and AE); included by E:/WorkSpace/ng-build/CMakeLists.txt (see ng_plugin there).
# The root CMakeLists.txt is the original build (powerof3-style CommonLibSSE in extern/).
ng_plugin(TARGET OxygenMeter2 NAME po3_OxygenMeter2 PLUGIN_NAME "Oxygen Meter 2" VERSION 1.1.1 AUTHOR "powerofthree and OsmosisWrench" ROOT "${CMAKE_CURRENT_LIST_DIR}"
    SOURCES src/main.cpp src/oxyMeter.cpp src/Events.cpp src/Menu.cpp
    INCLUDES "${CMAKE_CURRENT_LIST_DIR}/src" "${CMAKE_CURRENT_LIST_DIR}/include"
    PCH "${CMAKE_CURRENT_LIST_DIR}/src/PCH.h"
    DEFINES OXY_NG)
