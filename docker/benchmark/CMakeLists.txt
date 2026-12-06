# Headless benchmark for depth_clustering (replication helper, not upstream).
# Builds against the shared libraries produced by the upstream build in
# ${DC_LIB} (with catkin found: <build>/devel/lib).
cmake_minimum_required(VERSION 3.1)
project(dc_benchmark CXX)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_CXX_FLAGS_RELEASE "-O3")
set(DC_ROOT "" CACHE PATH "depth_clustering source root")
set(DC_LIB "${DC_ROOT}/lib" CACHE PATH "folder with the built depth_clustering libs (catkin: <build>/devel/lib)")
find_package(Eigen3 REQUIRED)
find_package(OpenCV REQUIRED)
find_package(Boost REQUIRED COMPONENTS system filesystem)
find_package(PCL QUIET COMPONENTS common io)
if(PCL_FOUND)
  add_definitions(-DPCL_FOUND)
endif()
include_directories(${DC_ROOT}/src ${DC_ROOT}/config
  SYSTEM ${EIGEN3_INCLUDE_DIR} ${OpenCV_INCLUDE_DIRS} ${PCL_INCLUDE_DIRS} ${Boost_INCLUDE_DIRS})
link_directories(${DC_LIB})
add_executable(dc_benchmark dc_benchmark.cpp)
target_link_libraries(dc_benchmark
  ground_remove image_labeler difference projections velodyne_utils
  folder_reader cloud identifiable
  ${PCL_LIBRARIES} ${OpenCV_LIBS} ${Boost_LIBRARIES} pthread)
