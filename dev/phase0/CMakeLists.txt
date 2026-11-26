# <summary>
# Builds wobbledock-phase0, the throwaway proof for PLAN.md phase 0.
# </summary>
# <remarks>
# The QML is compiled into the binary, so the binary can be copied to a
# stable path away from the build tree and still run. That matters because
# KWin matches a program to its launcher entry by the binary's real path.
# </remarks>
qt_add_executable(wobbledock-phase0 main.cpp)

qt_add_qml_module(wobbledock-phase0
    URI WobbledockPhase0
    VERSION 1.0
    QML_FILES Phase0.qml
)

target_link_libraries(wobbledock-phase0 PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2)
