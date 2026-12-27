set(DomesdayDuplicator_SOURCES
    aboutdialog.cpp aboutdialog.ui
    advancednamingdialog.cpp advancednamingdialog.ui
    amplitudemeasurement.cpp
    AudioResampler.cpp
    audiosynchronizer.cpp
    audiosyncdialog.cpp audiosyncdialog.ui
    automaticcapturedialog.cpp automaticcapturedialog.ui
    configuration.cpp
    configurationdialog.cpp configurationdialog.ui
    main.cpp
    mainwindow.cpp mainwindow.ui
    playercommunication.cpp
    playercontrol.cpp
    playerremotedialog.cpp playerremotedialog.ui
    qcustomplot.cpp
    QtLogger.cpp
    UsbDeviceBase.cpp
    UsbDeviceLibUsb.cpp
    UsbDeviceWinUsb.cpp
)

if(WIN32)
    # Embed Application.ico (and the Windows version resource) in the exe.
    list(APPEND DomesdayDuplicator_SOURCES resources.rc)
endif()

qt_add_resources(DomesdayDuplicator_SOURCES resources.qrc)

add_executable(DomesdayDuplicator WIN32 MACOSX_BUNDLE
    ${DomesdayDuplicator_SOURCES})

target_compile_definitions(DomesdayDuplicator PRIVATE
    QT_DEPRECATED_WARNINGS
)

target_link_libraries(DomesdayDuplicator PRIVATE
    Qt::Core
    Qt::Gui
    Qt::Widgets
    Qt::SerialPort
    ${LibUSB_LIBRARIES}
    ${SWRESAMPLE_LIBRARY}
    ${AVUTIL_LIBRARY}
)

target_include_directories(DomesdayDuplicator PRIVATE
    ${LibUSB_INCLUDE_DIRS}
    ${FFMPEG_INCLUDE_DIR}
    .
)

if(WIN32)
    target_compile_definitions(DomesdayDuplicator PRIVATE
        NOMINMAX
        QUSB_LIBRARY
    )

    target_link_libraries(DomesdayDuplicator PRIVATE
        AdvAPI32
        cfgmgr32
        winusb
    )
    if(MSVC)
        # onecoreuap.lib is part of the Windows SDK; MinGW has no drop-in
        # library with this name and does not need it for the WinUSB backend.
        target_link_libraries(DomesdayDuplicator PRIVATE onecoreuap)
    endif()
endif()

install(TARGETS DomesdayDuplicator
        BUNDLE DESTINATION .
        RUNTIME DESTINATION bin
)
