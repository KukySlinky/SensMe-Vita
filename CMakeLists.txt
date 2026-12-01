cmake_minimum_required(VERSION 3.10)

if(DEFINED ENV{VITASDK})
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
else()
  message(FATAL_ERROR "VITASDK environment variable is not set.")
endif()

project(SensMeVitaLauncher C)

include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "SensMe Launcher")
set(VITA_TITLEID "SENSME001")
set(VITA_VERSION "01.00")

set(SOURCES
  src/main.c
)

add_executable(SensMeVitaLauncher ${SOURCES})

target_link_libraries(SensMeVitaLauncher
  vita2d
  sqlite3
  png
  jpeg
  z
  m
  SceDisplay_stub
  SceGxm_stub
  SceSysmodule_stub
  SceCtrl_stub
  ScePgf_stub
  SceCommonDialog_stub
  SceAppMgr_stub
  SceRtc_stub
  ScePower_stub
)

vita_create_self(eboot.bin SensMeVitaLauncher UNSAFE)
vita_create_vpk(${VITA_TITLEID}.vpk ${VITA_TITLEID} eboot.bin
  VERSION ${VITA_VERSION}
  NAME ${VITA_APP_NAME}
)
