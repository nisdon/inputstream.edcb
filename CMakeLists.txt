cmake_minimum_required(VERSION 4.0)
project(inputstream.edcb)

set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${PROJECT_SOURCE_DIR})

enable_language(CXX)

if (WIN32)
  add_definitions(-D_WINDLL -D__WINDOWS__ -DTARGET_WINDOWS)
  set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /MT")
  set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /MTd")
else()
  set(CMAKE_FIND_LIBRARY_SUFFIXES ".a" ".so" ".dylib")
  add_definitions(-DBUILD_KODI_ADDON -DADDON_INSTANCE_VERSION_INPUTSTREAM_USED -D_ARMEL)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fPIC -O2 -s -std=c++14")
endif()

set(LIB_SOURCES ../EDCB/Common/PathUtil.cpp
				../EDCB/Common/StringUtil.cpp
				../EDCB/Common/CtrlCmdUtil.cpp
				../EDCB/Common/SendCtrlCmd.cpp)
set(LIB1_SOURCES ../tsreadex/servicefilter.cpp
				 ../tsreadex/aac.cpp
				 ../tsreadex/huffman.cpp
				 ../tsreadex/util.cpp)
set(CLIENT_SOURCES src/InputstreamMain.cpp
				   src/InputstreamSub.cpp
				   src/InputstreamSubTcp.cpp
				   src/InputstreamSubFile.cpp
				   src/Commands.cpp
				   src/Demuxer.cpp)
set(CLIENT_HEADERS src/InputstreamMain.h
				   src/InputstreamSub.h
				   src/InputstreamSubTcp.h
				   src/InputstreamSubFile.h
				   src/Commands.h
				   src/Demuxer.h)

include_directories(include ../EDCB/Common ../tsreadex)
link_directories(lib)

add_library(edcb.common ${LIB_SOURCES})
add_library(readex ${LIB1_SOURCES})
add_library(inputstream.edcb SHARED ${CLIENT_HEADERS} ${CLIENT_SOURCES})

if (WIN32)
  target_compile_definitions(edcb.common PUBLIC -DUNICODE -D_UNICODE)
  target_link_libraries(inputstream.edcb edcb.common readex libavformat.lib libavcodec.lib libavutil.lib aribcaption.lib Ws2_32 bcrypt)
else()
  target_link_options(inputstream.edcb PRIVATE -Wl,-Bsymbolic)
  target_link_libraries(inputstream.edcb PRIVATE edcb.common readex libavformat.a libavcodec.a libavutil.a)
endif()

configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/inputstream.edcb/addon.xml.in
  ${CMAKE_CURRENT_BINARY_DIR}/inputstream.edcb/addon.xml
  @ONLY
)

set_target_properties(inputstream.edcb PROPERTIES PREFIX "")

install(DIRECTORY ${PROJECT_BINARY_DIR}/inputstream.edcb/ DESTINATION .)
install(DIRECTORY inputstream.edcb/resources DESTINATION .)
install(TARGETS inputstream.edcb DESTINATION .)
install(FILES README.md ChangeLog.txt gpl-2.0.txt inputstream.edcb/icon.png DESTINATION .)
set(CPACK_PACKAGE_DIRECTORY ${PROJECT_SOURCE_DIR}/package)
set(CPACK_GENERATOR "ZIP")
set(CPACK_PACKAGE_NAME ${PROJECT_NAME})
set(CPACK_PACKAGE_FILE_NAME ${PROJECT_NAME})
include(CPack)
