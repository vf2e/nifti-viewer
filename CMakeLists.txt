cmake_minimum_required(VERSION 3.16)
project(nifti-viewer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

if(MSVC)
    add_compile_options(/bigobj /utf-8 /wd4100 /wd4189 /wd4267 /wd4244)
endif()

find_package(Qt5 5.15 REQUIRED COMPONENTS Core Gui Widgets Quick QuickControls2)

# ITK: MinGW -> MSYS2; MSVC -> magaim-qt prebuilt
if(MINGW)
    if(NOT ITK_ROOT)
        set(ITK_ROOT "C:/msys64/mingw64" CACHE PATH "MSYS2 MinGW ITK root")
    endif()

    if(NOT EXISTS "${ITK_ROOT}/include/ITK/itkImage.h")
        message(FATAL_ERROR
            "MinGW requires MSYS2 ITK. Run scripts/install-itk-msys2.bat\n"
            "Or: pacman -S mingw-w64-x86_64-itk mingw-w64-x86_64-gdcm mingw-w64-x86_64-eigen3")
    endif()

    set(ITK_INCLUDE_DIR "${ITK_ROOT}/include/ITK")
    set(ITK_LIBRARY_DIR "${ITK_ROOT}/lib")
    set(ITK_RUNTIME_DIR "${ITK_ROOT}/bin")
    set(ITK_EXTRA_INCLUDE_DIRS "${ITK_ROOT}/include/eigen3")

    file(GLOB _ITK_IMPORT_LIBS CONFIGURE_DEPENDS "${ITK_LIBRARY_DIR}/libITK*.dll.a")
    set(ITK_LIBRARIES ${_ITK_IMPORT_LIBS})
    foreach(_extra itkvnl itkvnl_algo itksys itkNetlibSlatec itkv3p_netlib itkzlib ITKMetaIO ITKniftiio)
        if(EXISTS "${ITK_LIBRARY_DIR}/lib${_extra}.dll.a")
            list(APPEND ITK_LIBRARIES "${ITK_LIBRARY_DIR}/lib${_extra}.dll.a")
        endif()
    endforeach()
    foreach(_gdcm gdcmMSFF gdcmIOD gdcmDSED gdcmDICT gdcmCommon gdcmcharls gdcmjpeg8 gdcmjpeg12 gdcmjpeg16 gdcmopenjp2 gdcmsocketxx)
        if(EXISTS "${ITK_LIBRARY_DIR}/lib${_gdcm}.dll.a")
            list(APPEND ITK_LIBRARIES "${ITK_LIBRARY_DIR}/lib${_gdcm}.dll.a")
        endif()
    endforeach()

elseif(MSVC)
    if(NOT ITK_ROOT)
        set(ITK_ROOT "D:/2025WorkSpace/magaim-qt/3dLib/itk/5.4.4/x64"
            CACHE PATH "magaim-qt MSVC ITK root")
    endif()

    if(NOT EXISTS "${ITK_ROOT}/include/ITK-5.4")
        message(FATAL_ERROR "MSVC ITK not found: ${ITK_ROOT}/include/ITK-5.4")
    endif()

    set(ITK_INCLUDE_DIR "${ITK_ROOT}/include/ITK-5.4")
    set(ITK_LIBRARY_DIR "${ITK_ROOT}/lib")
    set(ITK_RUNTIME_DIR "${ITK_ROOT}/bin")

    set(ITK_LIBRARIES
        ITKCommon-5.4 ITKIOImageBase-5.4 ITKIOGDCM-5.4
        itkdouble-conversion-5.4 itksys-5.4 itkvnl-5.4 itkvnl_algo-5.4
        itkv3p_netlib-5.4 itkNetlibSlatec-5.4 itkvcl-5.4
        ITKMetaIO-5.4 itkzlib-5.4 ITKTransform-5.4 ITKStatistics-5.4
        ITKIONIFTI-5.4 ITKIOTransformBase-5.4 ITKIOMeta-5.4
        ITKImageIntensity-5.4 ITKVNLInstantiation-5.4
    )
else()
    message(FATAL_ERROR "Use MinGW or MSVC toolchain.")
endif()

set(SOURCES
    src/main.cpp
    src/filedialoghelper.cpp
    src/dicom/dicomreader.cpp
    src/dicom/dicomimageprovider.cpp
    src/itk/itkviewer.cpp
    res.qrc
)

add_executable(nifti-viewer ${SOURCES})

target_include_directories(nifti-viewer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/dicom
    ${CMAKE_CURRENT_SOURCE_DIR}/src/itk
    ${ITK_INCLUDE_DIR}
)

if(ITK_EXTRA_INCLUDE_DIRS)
    target_include_directories(nifti-viewer PRIVATE ${ITK_EXTRA_INCLUDE_DIRS})
endif()

target_link_directories(nifti-viewer PRIVATE ${ITK_LIBRARY_DIR})

if(MINGW)
    target_link_options(nifti-viewer PRIVATE -Wl,--enable-auto-import)
    target_link_libraries(nifti-viewer PRIVATE
        Qt5::Core Qt5::Gui Qt5::Widgets Qt5::Quick Qt5::QuickControls2
        -Wl,--start-group ${ITK_LIBRARIES} -Wl,--end-group
    )
else()
    target_link_libraries(nifti-viewer PRIVATE
        Qt5::Core Qt5::Gui Qt5::Widgets Qt5::Quick Qt5::QuickControls2
        ${ITK_LIBRARIES}
    )
endif()

set_target_properties(nifti-viewer PROPERTIES
    WIN32_EXECUTABLE TRUE
    OUTPUT_NAME "nifti-viewer"
)

if(WIN32)
    get_target_property(_qmake_executable Qt5::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin_dir "${_qmake_executable}" DIRECTORY)

    if(MINGW)
        set(_windeployqt_extra_flags --compiler-runtime)
    else()
        set(_windeployqt_extra_flags)
    endif()

    add_custom_command(TARGET nifti-viewer POST_BUILD
        COMMAND "${_qt_bin_dir}/windeployqt.exe"
            --qmldir "${CMAKE_SOURCE_DIR}/ui"
            --no-translations
            ${_windeployqt_extra_flags}
            "$<TARGET_FILE:nifti-viewer>"
        COMMENT "Deploying Qt/QML runtime (windeployqt)"
    )

    if(EXISTS "${ITK_RUNTIME_DIR}")
        add_custom_command(TARGET nifti-viewer POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${ITK_RUNTIME_DIR}" "$<TARGET_FILE_DIR:nifti-viewer>"
            COMMENT "Copying ITK runtime DLLs"
        )
    endif()
endif()
