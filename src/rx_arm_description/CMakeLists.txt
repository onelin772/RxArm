cmake_minimum_required(VERSION 3.5)
project(rx_arm_description)

# Default to C99
if(NOT CMAKE_C_STANDARD)
  set(CMAKE_C_STANDARD 99)
endif()

# Default to C++14
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 14)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Find dependencies
find_package(ament_cmake REQUIRED)
find_package(urdf REQUIRED)
find_package(xacro REQUIRED)

# Install directories
install(DIRECTORY
  assets
  meshes
  DESTINATION share/${PROJECT_NAME}/
)

# Install URDF and SRDF files
install(FILES
  TRLC-DK1-Follower.urdf
  TRLC-DK1-Follower.srdf
  collision_trlc-dk1.yml
  DESTINATION share/${PROJECT_NAME}/
)

# Create launch directory
install(DIRECTORY launch/ DESTINATION share/${PROJECT_NAME}/launch)

# Test
if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()