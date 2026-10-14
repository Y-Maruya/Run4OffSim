#----------------------------------------------------------------------------
# Setup the project
cmake_minimum_required(VERSION 3.16...3.24)
project(SimCalModule)

#----------------------------------------------------------------------------
# Find Geant4 package, activating all available UI and Vis drivers by default
# You can set WITH_GEANT4_UIVIS to OFF via the command line or ccmake/cmake-gui
# to build a batch mode only executable
#
option(WITH_GEANT4_UIVIS "Build example with Geant4 UI and Vis drivers" ON)
if(WITH_GEANT4_UIVIS)
  find_package(Geant4 REQUIRED ui_all vis_all)
else()
  find_package(Geant4 REQUIRED)
endif()

#----------------------------------------------------------------------------
# Find ROOT
#
find_package(ROOT REQUIRED)
message(STATUS "Found ROOT: ${ROOT_DIR}.")
add_definitions(-DWITHROOT)
include_directories(${ROOT_INCLUDE_DIRS})
#----------------------------------------------------------------------------
# Setting pythia8 on LCG
find_package(PkgConfig REQUIRED)

# pythia8-config を使って include と lib を取得
execute_process(COMMAND $ENV{PYTHIA8}/bin/pythia8-config --cxxflags OUTPUT_VARIABLE PYTHIA8_CXX_FLAGS OUTPUT_STRIP_TRAILING_WHITESPACE)
execute_process(COMMAND $ENV{PYTHIA8}/bin/pythia8-config --libs OUTPUT_VARIABLE PYTHIA8_LIBS OUTPUT_STRIP_TRAILING_WHITESPACE)

# 変数の設定
set(PYTHIA8_INCLUDE_DIR "$ENV{PYTHIA8}/include")
set(PYTHIA8_LIBRARY "$ENV{PYTHIA8}/lib/libpythia8.so")

include_directories(${PYTHIA8_INCLUDE_DIR})
link_directories("$ENV{PYTHIA8}/lib")

message(STATUS "PYTHIA8 Include Dir: ${PYTHIA8_INCLUDE_DIR}")
message(STATUS "PYTHIA8 Libraries: ${PYTHIA8_LIBRARY}")
#----------------------------------------------------------------------------
# Setup Geant4 include directories and compile definitions
# Setup include directory for this project
#
include(${Geant4_USE_FILE})
include_directories(${PROJECT_SOURCE_DIR}/include)

#----------------------------------------------------------------------------
# Locate sources and headers for this project
# NB: headers are included so they will show up in IDEs
#
file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

#----------------------------------------------------------------------------
# Add the executable, and link it to the Geant4 libraries
#
add_executable(SimCalModule SimCalModule.cc ${sources} ${headers})
target_link_libraries(SimCalModule ${Geant4_LIBRARIES} ${ROOT_LIBRARIES} ${PYTHIA8_LIBRARY})

find_package(yaml-cpp REQUIRED)
add_executable(DigitizeSim digitization/DigitizeSim.cc)
target_compile_features(DigitizeSim PRIVATE cxx_std_17)
target_link_libraries(DigitizeSim PRIVATE ROOT::Core ROOT::RIO ROOT::Tree ROOT::MathCore yaml-cpp)

#----------------------------------------------------------------------------
# Copy all scripts to the build directory. This is so that we can
# run the executable directly because itrelies on these scripts being
# in the current working directory.
#
set(SimCalModule_SCRIPTS
  run.mac
  vis.mac
  gui.mac
  )

foreach(_script ${SimCalModule_SCRIPTS})
  configure_file(
    ${PROJECT_SOURCE_DIR}/${_script}
    ${PROJECT_BINARY_DIR}/${_script}
    COPYONLY
    )
endforeach()

#----------------------------------------------------------------------------
# For internal Geant4 use - but has no effect if you build this
# example standalone
#
add_custom_target(CalorimeterModule DEPENDS SimCalModule_300mmFe)

#----------------------------------------------------------------------------
# Install the executable to 'bin' directory under CMAKE_INSTALL_PREFIX
#
set(CMAKE_INSTALL_PREFIX ${PROJECT_SOURCE_DIR}/)
install(TARGETS SimCalModule DigitizeSim DESTINATION bin)

# The simulation remains independent of GenFit. The optional reconstruction
# builds GenFit into the build directory unless GENFIT_ROOT is supplied.
option(BUILD_MDT_RECO "Build standalone MDT reconstruction" OFF)
set(GENFIT_ROOT "" CACHE PATH "Preinstalled GenFit prefix; empty builds a local copy")
if(BUILD_MDT_RECO)
  if(NOT GENFIT_ROOT)
    set(_genfit_libdir lib64)
    include(ExternalProject)
    set(GENFIT_ROOT "${CMAKE_CURRENT_BINARY_DIR}/_deps/genfit-install")
    file(MAKE_DIRECTORY "${GENFIT_ROOT}/include")
    ExternalProject_Add(genfit_external
      GIT_REPOSITORY https://github.com/GenFit/GenFit.git
      GIT_TAG 1eceeb70a6fce8e32001639241a4dccae39c4789
      PREFIX "${CMAKE_CURRENT_BINARY_DIR}/_deps/genfit"
      UPDATE_DISCONNECTED TRUE
      PATCH_COMMAND ${CMAKE_COMMAND} -E rm -f <SOURCE_DIR>/cmake/FindEigen3.cmake
      CMAKE_ARGS -DCMAKE_INSTALL_PREFIX=${GENFIT_ROOT} -DBUILD_TESTING=OFF
                 -DCMAKE_PREFIX_PATH=${CMAKE_PREFIX_PATH}
      BUILD_BYPRODUCTS "${GENFIT_ROOT}/lib64/libgenfit2.so"
    )
  else()
    if(EXISTS "${GENFIT_ROOT}/lib64/libgenfit2.so")
      set(_genfit_libdir lib64)
    else()
      set(_genfit_libdir lib)
    endif()
  endif()
  add_library(GenFit::genfit2 SHARED IMPORTED GLOBAL)
  set_target_properties(GenFit::genfit2 PROPERTIES
    IMPORTED_LOCATION "${GENFIT_ROOT}/${_genfit_libdir}/libgenfit2.so"
    INTERFACE_INCLUDE_DIRECTORIES "${GENFIT_ROOT}/include")
  if(TARGET genfit_external)
    add_dependencies(GenFit::genfit2 genfit_external)
  endif()
  add_executable(MDTReco reconstruction/MDTRecoMain.cc reconstruction/MDTTrackFitter.cc reconstruction/TruthMDTTrackBuilder.cc src/MuonFieldModel.cc)
  target_include_directories(MDTReco PRIVATE ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/reconstruction)
  target_link_libraries(MDTReco PRIVATE GenFit::genfit2 ROOT::Core ROOT::RIO ROOT::Tree ROOT::Physics ROOT::Geom)
  enable_testing()
  add_executable(FieldAdaptersTest tests/FieldAdaptersTest.cc src/Run4Field.cc src/MuonFieldModel.cc)
  target_include_directories(FieldAdaptersTest PRIVATE ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/reconstruction)
  target_link_libraries(FieldAdaptersTest PRIVATE GenFit::genfit2 ${Geant4_LIBRARIES} ROOT::Core ROOT::Physics)
  add_test(NAME FieldAdapters COMMAND FieldAdaptersTest)
endif()

# Keep example macros available when running from the build directory.
file(COPY ${PROJECT_SOURCE_DIR}/configs DESTINATION ${PROJECT_BINARY_DIR})
