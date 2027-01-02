cmake_minimum_required(VERSION 3.28)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/ZufyUI/core/Foundation.h" version_line
    REGEX "^#define ZufyUI_VERSION_STRING ")
string(REGEX MATCH "[0-9]+[.][0-9]+[.][0-9]+" zufyui_version "${version_line}")
project(ZufyUI VERSION "${zufyui_version}" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(ZUFYUI_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

function(zufyui_interface target)
    add_library(${target} INTERFACE)
    target_compile_features(${target} INTERFACE cxx_std_20)
    target_compile_definitions(${target} INTERFACE UNICODE _UNICODE WIN32 _WINDOWS)
    target_include_directories(${target} INTERFACE "${ZUFYUI_INCLUDE_DIR}")
    target_compile_options(${target} INTERFACE
        $<$<CXX_COMPILER_ID:MSVC>:/bigobj>)
endfunction()

zufyui_interface(ZufyUI_core)
target_sources(ZufyUI_core INTERFACE
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/Application.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/CoreTypes.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/Foundation.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/GlobalSignals.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/Layouts.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/Menu.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/PageHost.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/Signals.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/StyleBridge.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/Typography.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/UIElement.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/Window.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/WindowAccessibility.inl"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/core/WindowMenu.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/style/Style.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/platform/FrameClock.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/platform/Acrylic.h"
)
add_library(ZufyUI::Core ALIAS ZufyUI_core)

zufyui_interface(ZufyUI_platform)
target_link_libraries(ZufyUI_platform INTERFACE ZufyUI_core)
target_sources(ZufyUI_platform INTERFACE
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/platform/DragDrop.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/platform/HwndView.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/platform/Input.h"
)
add_library(ZufyUI::Platform ALIAS ZufyUI_platform)

zufyui_interface(ZufyUI_drawing)
target_link_libraries(ZufyUI_drawing INTERFACE ZufyUI_platform)
target_sources(ZufyUI_drawing INTERFACE
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/drawing/Images.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/drawing/Vector.h"
)
add_library(ZufyUI::Drawing ALIAS ZufyUI_drawing)

zufyui_interface(ZufyUI_controls)
target_link_libraries(ZufyUI_controls INTERFACE ZufyUI_drawing ZufyUI_platform)
target_sources(ZufyUI_controls INTERFACE
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/controls/WidgetBase.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/controls/BasicControls.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/controls/ComboToggleControls.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/controls/InputScrollingControls.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/controls/NavigationSplitControls.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/controls/DrawerTextSettingsControls.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/controls/MenuPanelsControls.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/controls/FlyoutControls.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/controls/FeedbackControls.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/controls/DateTimeControls.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/controls/ExtraFormControls.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/controls/Icons.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/drawing/Draw.h"
)
add_library(ZufyUI::Controls ALIAS ZufyUI_controls)

zufyui_interface(ZufyUI_data)
target_link_libraries(ZufyUI_data INTERFACE ZufyUI_controls)
target_sources(ZufyUI_data INTERFACE
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/data/DataEditing.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/data/ViewCore.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/data/ListView.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/data/TableView.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/data/TreeView.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/data/DataGrid.h"
)
add_library(ZufyUI::Data ALIAS ZufyUI_data)

zufyui_interface(ZufyUI_charts)
target_link_libraries(ZufyUI_charts INTERFACE ZufyUI_core ZufyUI_controls)
target_sources(ZufyUI_charts INTERFACE
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/charts/Charts.h"
)
add_library(ZufyUI::Charts ALIAS ZufyUI_charts)

zufyui_interface(ZufyUI_services)
target_link_libraries(ZufyUI_services INTERFACE ZufyUI_controls ZufyUI_platform)
target_sources(ZufyUI_services INTERFACE
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/services/WindowTool.h"
)
add_library(ZufyUI::Services ALIAS ZufyUI_services)

zufyui_interface(ZufyUI_professional)
target_link_libraries(ZufyUI_professional INTERFACE ZufyUI_data ZufyUI_platform)
target_sources(ZufyUI_professional INTERFACE
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/professional/Professional.h"
)
add_library(ZufyUI::Professional ALIAS ZufyUI_professional)

zufyui_interface(ZufyUI_dsl)
target_link_libraries(ZufyUI_dsl INTERFACE ZufyUI_controls ZufyUI_data ZufyUI_charts)
target_sources(ZufyUI_dsl INTERFACE
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/dsl/Dsl.h"
)
add_library(ZufyUI::Dsl ALIAS ZufyUI_dsl)

zufyui_interface(ZufyUI_all)
target_link_libraries(ZufyUI_all INTERFACE
    ZufyUI_core ZufyUI_platform ZufyUI_drawing ZufyUI_controls
    ZufyUI_data ZufyUI_charts ZufyUI_services ZufyUI_professional ZufyUI_dsl)
target_sources(ZufyUI_all INTERFACE
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUIWidgets.h"
    "${ZUFYUI_INCLUDE_DIR}/ZDataViewer.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUIWindowTool.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUIProfessional.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUIDsl.h"
)
add_library(ZufyUI::All ALIAS ZufyUI_all)

zufyui_interface(ZufyUI_settings)
target_sources(ZufyUI_settings INTERFACE
    "${ZUFYUI_INCLUDE_DIR}/ZufyUISettings.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/services/SettingsStore.h")
add_library(ZufyUI::Settings ALIAS ZufyUI_settings)

zufyui_interface(ZufyUI_resources)
target_sources(ZufyUI_resources INTERFACE
    "${ZUFYUI_INCLUDE_DIR}/ZufyUIResources.h"
    "${ZUFYUI_INCLUDE_DIR}/ZufyUI/services/Resources.h")
add_library(ZufyUI::Resources ALIAS ZufyUI_resources)

zufyui_interface(ZufyUI_declarative)
target_link_libraries(ZufyUI_declarative INTERFACE ZufyUI_all ZufyUI_resources)
target_sources(ZufyUI_declarative INTERFACE "${ZUFYUI_INCLUDE_DIR}/ZufyUIDeclarative.h")
add_library(ZufyUI::Declarative ALIAS ZufyUI_declarative)

function(zufyui_smoke target source target_link)
    add_executable(${target} "${source}")
    target_link_libraries(${target} PRIVATE ${target_link})
    set_target_properties(${target} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../build/cmake/bin"
    )
endfunction()

zufyui_smoke(zufyui_cmake_core_smoke tests/cmake_core_smoke.cpp ZufyUI_core)
zufyui_smoke(zufyui_cmake_data_smoke tests/cmake_data_smoke.cpp ZufyUI_data)
zufyui_smoke(zufyui_cmake_smoke tests/cmake_header_smoke.cpp ZufyUI_all)

zufyui_smoke(zufyui_cmake_companion_smoke tests/cmake_companion_smoke.cpp ZufyUI::Declarative)
target_link_libraries(zufyui_cmake_companion_smoke PRIVATE ZufyUI::Settings)

option(ZUFYUI_BUILD_CPP20_MODULES "Build optional MSVC C++20 named modules" OFF)
if(ZUFYUI_BUILD_CPP20_MODULES)
    if(NOT MSVC)
        message(FATAL_ERROR "ZUFYUI_BUILD_CPP20_MODULES currently requires MSVC")
    endif()
    find_program(ZUFYUI_POWERSHELL NAMES pwsh powershell REQUIRED)
    add_custom_target(ZufyUICpp20Modules ALL
        COMMAND "${ZUFYUI_POWERSHELL}" -NoProfile -ExecutionPolicy Bypass
            -File "${CMAKE_CURRENT_SOURCE_DIR}/../tools/build_modules.ps1"
            -Platform x64 -Configuration $<CONFIG>
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/.."
        VERBATIM
    )
endif()
