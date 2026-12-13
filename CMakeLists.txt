cmake_minimum_required(VERSION 3.21)

project(CYREDCompanion VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Test)
qt_standard_project_setup()

enable_testing()

# Compiler warnings shared by every target
add_library(cyred_warnings INTERFACE)
if(MSVC)
    target_compile_options(cyred_warnings INTERFACE /W4 /utf-8)
else()
    target_compile_options(cyred_warnings INTERFACE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# core: business logic, QtCore only (no widgets)
# ---------------------------------------------------------------------------
add_library(cyred_core STATIC
    src/core/Stat.h            src/core/Stat.cpp
    src/core/Role.h            src/core/Role.cpp
    src/core/SkillCatalog.h    src/core/SkillCatalog.cpp
    src/core/Character.h       src/core/Character.cpp
    src/core/CharacterRepository.h src/core/CharacterRepository.cpp
    src/core/DiceRoller.h      src/core/DiceRoller.cpp
    src/core/RollFormatter.h   src/core/RollFormatter.cpp
    src/core/ColumnSplit.h     src/core/ColumnSplit.cpp
    src/core/WeaponCatalog.h   src/core/WeaponCatalog.cpp
    src/core/WeaponAttack.h    src/core/WeaponAttack.cpp
    src/core/CyberwareCatalog.h src/core/CyberwareCatalog.cpp
)
target_include_directories(cyred_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(cyred_core PUBLIC Qt6::Core PRIVATE cyred_warnings)

# ---------------------------------------------------------------------------
# ui: widgets, shared by the application and the widget tests
# ---------------------------------------------------------------------------
add_library(cyred_ui STATIC
    src/ui/CharacterSelectDialog.h src/ui/CharacterSelectDialog.cpp src/ui/CharacterSelectDialog.ui
    src/ui/CharacterSheetWindow.h  src/ui/CharacterSheetWindow.cpp  src/ui/CharacterSheetWindow.ui
    src/ui/WheelGuard.h            src/ui/WheelGuard.cpp
    src/ui/InventoryItemDialog.h   src/ui/InventoryItemDialog.cpp
    src/ui/ImplantDialog.h         src/ui/ImplantDialog.cpp
    src/ui/StatPairEditor.h        src/ui/StatPairEditor.cpp
    src/ui/ArrowSpinBox.h          src/ui/ArrowSpinBox.cpp
    src/ui/MainFrame.h             src/ui/MainFrame.cpp
    src/ui/EditableLabel.h         src/ui/EditableLabel.cpp
    src/ui/StoryWidget.h           src/ui/StoryWidget.cpp
    src/ui/StoryDialog.h           src/ui/StoryDialog.cpp
)
set_target_properties(cyred_ui PROPERTIES AUTOUIC ON AUTOMOC ON)
target_link_libraries(cyred_ui PUBLIC cyred_core Qt6::Widgets PRIVATE cyred_warnings)

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------
qt_add_executable(CYREDCompanion
    src/main.cpp
)
target_link_libraries(CYREDCompanion PRIVATE cyred_ui cyred_warnings)
set_target_properties(CYREDCompanion PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS CYREDCompanion
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# ---------------------------------------------------------------------------
# Tests (Qt Test, registered in CTest)
# ---------------------------------------------------------------------------
function(cyred_add_test name)
    qt_add_executable(${name} tests/${name}.cpp)
    target_link_libraries(${name} PRIVATE cyred_core Qt6::Test cyred_warnings)
    add_test(NAME ${name} COMMAND ${name})
    if(WIN32)
        # Make the Qt DLLs reachable when ctest runs the test executables
        set_tests_properties(${name} PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    endif()
endfunction()

# Widget tests: linked with cyred_ui, run on the offscreen platform (no display needed).
function(cyred_add_widget_test name)
    cyred_add_test(${name})
    target_link_libraries(${name} PRIVATE cyred_ui)
    set_property(TEST ${name} APPEND PROPERTY ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

cyred_add_test(tst_dice)
cyred_add_test(tst_formatter)
cyred_add_test(tst_character)
cyred_add_test(tst_repository)
cyred_add_test(tst_columns)
cyred_add_test(tst_weapons)
cyred_add_test(tst_cyberware)
cyred_add_widget_test(tst_sheet)
cyred_add_widget_test(tst_arrowspinbox)
cyred_add_widget_test(tst_mainframe)
