cmake_minimum_required(VERSION 3.10)

if(DEFINED ENV{VITASDK})
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
endif()

project(SensMeVitaLauncher C)

set(VITA_APP_NAME "SensMe Launcher")
set(VITA_TITLEID "SENSME001")
set(VITA_VERSION "01.00")

# Archivos fuente
set(SOURCES
  src/main.c
)

add_executable(SensMeVitaLauncher ${SOURCES})

# Librerías necesarias para SQLite, VitaSDK y renderizado gráfico 2D
target_link_libraries(SensMeVitaLauncher
  vita2d
  sqlite3
  png
  jpeg
  z
  math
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

# Generación automática del paquete VPK
vita_create_stubs()
vita_make_velf(SensMeVitaLauncher.velf SensMeVitaLauncher)
vita_make_eboot(eboot.bin SensMeVitaLauncher.velf NAME ${VITA_APP_NAME} TITLEID ${VITA_TITLEID})
vita_make_vpk(${VITA_TITLEID}.vpk ${VITA_TITLEID} eboot.bin
  NAME ${VITA_APP_NAME}
)
