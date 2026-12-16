cmake_minimum_required(VERSION 3.10)
project(turbulans CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs ml)

add_library(turb_features STATIC src/features.cpp src/exposure.cpp src/report.cpp)
target_include_directories(turb_features PUBLIC src ${OpenCV_INCLUDE_DIRS})
target_link_libraries(turb_features PUBLIC ${OpenCV_LIBS})

add_executable(turb_train src/train.cpp)
target_link_libraries(turb_train PRIVATE turb_features)

add_executable(turb_predict src/predict.cpp)
target_link_libraries(turb_predict PRIVATE turb_features)

add_executable(turb_csv src/train_csv.cpp)
target_link_libraries(turb_csv PRIVATE turb_features)
