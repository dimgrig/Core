if(QT_VERSION_MAJOR EQUAL 6)
    core_add_library(core-widgets-lib
        QT Core Gui Widgets Svg StateMachine
        DEPENDS core-lib core-journal-lib core-modbus-lib
        INCLUDES bindings
    )
    qt_add_resources(CORE_WIDGETS_RESOURCES_QRC
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/core_widgets_resources.qrc)
else()
    core_add_library(core-widgets-lib
        QT Core Gui Widgets Svg #StateMachine
        DEPENDS core-lib core-journal-lib core-modbus-lib
        INCLUDES bindings
    )
    qt5_add_resources(CORE_WIDGETS_RESOURCES_QRC
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/core_widgets_resources.qrc)
endif()

target_sources(core-widgets-lib PRIVATE
    ${CORE_WIDGETS_RESOURCES_QRC}
    AboutPanel.cpp
    AspectRatioPixmapLabel.cpp
    AsyncWaiter.cpp
    Auth.cpp
    CalendarWidget.cpp
    ComboBoxDialog.cpp
    ConnectionButton.cpp
    DateTimeRangeWidget.cpp
    DetailListWidget.cpp
    DocxExporter.cpp
    DoubleSpinBoxDialog.cpp
    DynamicListPanel.cpp
    DynamicListWidget.cpp
    FlowLayout.cpp
    FocusWatcher.cpp
    IUserRoleManager.cpp
    IconManager.cpp
    MenuBar.cpp
    MenuCornerWidget.cpp
    MessageBox.cpp
    MockUserRoleManager.cpp
    ModbusClientWidget.cpp
    ModbusRegistersViewWidget.cpp
    ModbusSettingsUI.cpp
    MultiSelectWidget.cpp
    RotatedLabel.cpp
    RoundedLabel.cpp
    StandSerialProvider.cpp
    TabBarHorizontalText.cpp
    UniversalFormWidget.cpp
    User.cpp
    WidgetResizeMixin.cpp
    aqp.cpp
    bindings/AdvancedClickablePixmapLabelBinding.cpp
    bindings/BindingFactory.cpp
    bindings/BindingManager.cpp
    bindings/BitAwareBindingManager.cpp
    bindings/CheckBoxBinding.cpp
    bindings/ClickablePixmapLabelBinding.cpp
    bindings/ComboBoxBinding.cpp
    bindings/DoubleSpinBoxBinding.cpp
    bindings/LabelBinding.cpp
    bindings/LineEditBinding.cpp
    bindings/PixmapLabelBinding.cpp
    bindings/RegisterBinding.cpp
    bindings/SpinBoxBinding.cpp
    functions_widgets.cpp

    AboutPanel.h
    AsyncWaiter.h
    AspectRatioPixmapLabel.h
    Auth.h
    CalendarWidget.h
    ComboBoxDialog.h
    ConnectionButton.h
    DateTimeRangeWidget.h
    DetailListWidget.h
    DocxExporter.h
    DoubleSpinBoxDialog.h
    DynamicListPanel.h
    DynamicListWidget.h
    FlowLayout.h
    FocusWatcher.h
    IUserRoleManager.h
    IUsersProvider.h
    IconManager.h
    MenuBar.h
    MenuCornerWidget.h
    MessageBox.h
    MockUserRoleManager.h
    ModbusClientWidget.h
    ModbusRegistersViewWidget.h
    ModbusSettingsUI.h
    MultiSelectWidget.h
    RotatedLabel.h
    RoundedLabel.h
    SpinBoxEditor.h
    StandSerialProvider.h
    TabBarHorizontalText.h
    UniversalFormWidget.h
    User.h
    WidgetResizeMixin.h
    aqp.h
    core-widgets-lib-global.h
    icons.h
    bindings/AdvancedClickablePixmapLabelBinding.h
    bindings/BindingFactory.h
    bindings/BindingManager.h
    bindings/BitAwareBindingManager.h
    bindings/CheckBoxBinding.h
    bindings/ClickablePixmapLabelBinding.h
    bindings/ComboBoxBinding.h
    bindings/DoubleSpinBoxBinding.h
    bindings/LabelBinding.h
    bindings/LineEditBinding.h
    bindings/PixmapLabelBinding.h
    bindings/RegisterBinding.h
    bindings/SpinBoxBinding.h
    functions_widgets.h

    uis/Auth.ui
    uis/User.ui
    uis/Users.ui
    uis/about.ui
    uis/combobox_dialog.ui
    uis/doublespinbox_dialog.ui
    uis/menu_corner_widget.ui
    uis/modbus_settings.ui
    uis/settings.ui
)

# ── SCPISettingsUI - только если CORE_ENABLE_SERIAL ──────────
if(CORE_ENABLE_SERIAL)
    target_sources(core-widgets-lib PRIVATE
        SCPISettingsUI.cpp
        SCPISettingsUI.h
        uis/scpi_settings.ui
    )
endif()

target_include_directories(core-widgets-lib PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${CORE_INSTALL_INCLUDEDIR}>
    $<INSTALL_INTERFACE:${CORE_INSTALL_INCLUDEDIR}/core-widgets-lib>
)

if(QT_VERSION_MAJOR EQUAL 6)
    target_link_libraries(core-widgets-lib PRIVATE Qt6::Core5Compat)
endif()
