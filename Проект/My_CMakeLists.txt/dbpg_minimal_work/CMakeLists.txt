cmake_minimum_required(VERSION 3.17.0)


# default to Release build (it's what most people will use, except cegui devs)
#=====================set kind of build: Debug Build ====================== 
if (NOT CMAKE_BUILD_TYPE)
    set( CMAKE_BUILD_TYPE Debug CACHE STRING "Sets the configuration to build (Release, Debug, etc...)")
endif()
#============================================================================

# set names for applications
set (APP_CREATE  storage_server_create)
set (APP_ADD     storage_client_add)
set (APP_SAVEDB  storage_client_saveToDB)


set(LIBRARY_NAME "dbpg")
project(${LIBRARY_NAME} VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
#set(CMAKE_CXX_EXTENSIONS OFF)

find_package(glog REQUIRED)
find_package(nlohmann_json 3.9 REQUIRED)
#set_target_properties(nlohmann_json::nlohmann_json PROPERTIES
# INTERFACE_COMPILE_DEFINITIONS "JSON_USE_IMPLICIT_CONVERSIONS=\$<BOOL:OFF>"
#)
set_target_properties(nlohmann_json::nlohmann_json PROPERTIES
 INTERFACE_COMPILE_DEFINITIONS "JSON_USE_IMPLICIT_CONVERSIONS=\$<BOOL:ON>"
)


find_package(ZLIB)

find_package(OpenCV REQUIRED)
find_package(Boost REQUIRED)
#find_package(Boost 1.76.0 COMPONENTS iostreams)
#find_package(Boost 1.76.0 COMPONENTS serialization)


find_package(Boost COMPONENTS system iostreams)      # my addon dont find 'iostreams'     without this line
find_package(Boost COMPONENTS serialization)  # my addon dont find 'serialization' without this line

find_package(PostgreSQL REQUIRED)




set(HEADERS
            include/dbpg/DescriptorsDB.h
            include/dbpg/Filesystem.h

            include/dbpg/class_connectionToDB.h
            include/dbpg/class_DBWorker.h
            include/dbpg/configDB.h

            include/dbpg/reader_png.h
            include/dbpg/reader.h


            include/dbpg/tmk_fabricWriterDB.h
            include/dbpg/tmk_writerDB_abstract.h
            include/dbpg/tmk_writerDB_billet.h
            include/dbpg/tmk_writerDB_mandrel.h
            include/dbpg/tmk_writerDB_pipe.h

            include/dbpg/tmkexception.h
   )


set(SOURCES
            src/DescriptorsDB.cpp
            src/Filesystem.cpp

            src/class_connectionToDB.cpp
            src/class_DBWorker.cpp
            src/configDB.cpp

            src/reader_png.cpp

            src/tmk_fabricWriterDB.cpp
            src/tmk_writerDB_billet_v200.cpp
            src/tmk_writerDB_mandrel_v200.cpp
            src/tmk_writerDB_pipe_v200.cpp

            )

add_library(${LIBRARY_NAME} SHARED
                            ${SOURCES}
                            ${HEADERS}
           )

           

target_include_directories( ${LIBRARY_NAME} PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)



# include from lib storage
target_include_directories( ${LIBRARY_NAME} PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/../libstorage/include)
# include pq 
target_include_directories( ${LIBRARY_NAME} PUBLIC  ${PostgreSQL_INCLUDE_DIRS})
# include dir with lib libstorage
target_include_directories( ${LIBRARY_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../libstorage/build)


target_link_libraries(${LIBRARY_NAME}     PUBLIC 
                                           -lrt
                                           -lpthread
                                          # opencv_core
                                           ZLIB::ZLIB
                                           opencv_imgproc
                                           opencv_highgui
                                           glog::glog
                                           nlohmann_json::nlohmann_json
                                           #${PQXX_LIBRARIES}
                                           ${PostgreSQL_LIBRARIES}
                                           #Boost::Boost
                                           ${Boost_LIBRARIES} 
                                           boost_iostreams
                                           Boost::iostreams
                                           Boost::serialization
                                           storage
                     )



#============  libpng [1]===============================
# lib png - write/read png files
# http://www.libpng.org/pub/png/libpng.html
# https://cmake.org/cmake/help/latest/module/FindPNG.html

find_package(PNG REQUIRED)
if(PNG_FOUND)
    message("!!!libpng is Found!!!")
    include_directories(${PNG_INCLUDE_DIR})
    target_link_libraries(${LIBRARY_NAME} PRIVATE ${PNG_LIBRARY})
endif(PNG_FOUND)
#============  libpng [2]===============================



#====================== Gtest [1]=======================================
# Build googletest
# add_subdirectory(external/googletest)

# Build googletest
find_package(GTest REQUIRED)
# add_subdirectory(external/googletest)
include_directories(${GTEST_INCLUDE_DIR})

#Link test target against gtest libraries
target_link_libraries(${LIBRARY_NAME}  PUBLIC gtest gtest_main)
#========================Gtest [2]================================================











#set(CMAKE_EXE_LINKER_FLAGS ${CMAKE_EXE_LINKER_FLAGS} -L/${CMAKE_CURRENT_SOURCE_DIR}/../libstorage/build -lstorage)


# ---------- set targets -------------

# include dir of OpenCV
#include_directories(${OpenCV_INCLUDE_DIRS})




#add_executable(
#  ${APP_CREATE}

#  tests/examples/fake_server.cpp
 
#)


add_executable(
              ${APP_CREATE}

              tests/examples/first.h
              tests/examples/first.cpp
              #tests/examples/mock_first.cpp
              include/dbpg/configDB.h
              src/configDB.cpp
              )


target_link_libraries  (${APP_CREATE} PUBLIC  ${LIBRARY_NAME})
target_compile_features(${APP_CREATE} PUBLIC cxx_std_20)


add_executable(
                ${APP_ADD}

                tests/examples/middle.h
                tests/examples/middle.cpp
                #tests/examples/mock_middle.cpp
                include/dbpg/configDB.h
                src/configDB.cpp
              )

target_link_libraries  (${APP_ADD} PUBLIC ${LIBRARY_NAME})
target_compile_features(${APP_ADD} PUBLIC cxx_std_20)



add_executable(
               ${APP_SAVEDB}

               tests/examples/middle_taskSaveToDB.h
               tests/examples/middle_taskSaveToDB.cpp 
               #tests/examples/mock_last.cpp
               include/dbpg/configDB.h
               src/configDB.cpp
              )


target_link_libraries  (${APP_SAVEDB} PUBLIC ${LIBRARY_NAME})
target_compile_features(${APP_SAVEDB} PUBLIC cxx_std_20)







#### Tests ####
if (NOT WITHOUT_TESTING)
    set(LIBRARY_TESTS ${LIBRARY_NAME}-tests)
    add_executable(${LIBRARY_TESTS}
            tests/FsStorageTests.cpp
            )
    target_link_libraries(${LIBRARY_TESTS} ${GTEST_LIBRARY} ${GTEST_MAIN_LIBRARIES} ${LIBRARY_NAME})
    target_compile_definitions(${LIBRARY_TESTS} PRIVATE TEST_LOCAL_DATA_DIR="${TEST_LOCAL_DATA_DIR}" ROOT_DIR="${ROOT_DIR}")
    set_property(TARGET ${LIBRARY_TESTS} PROPERTY RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests)
    add_test(NAME ${LIBRARY_TESTS} COMMAND $<TARGET_FILE:${LIBRARY_TESTS}>)
endif ()
