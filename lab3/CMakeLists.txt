cmake_minimum_required(VERSION 3.16)
project(HospitalManagement CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(HOSPITAL_SOURCES
    src/analytics.cpp
    src/appointments.cpp
    src/billing.cpp
    src/contact.cpp
    src/emergency.cpp
    src/equipment.cpp
    src/hospital.cpp
    src/hr.cpp
    src/laboratory.cpp
    src/people.cpp
    src/pharmacy.cpp
    src/records.cpp
    src/wards.cpp
)

add_library(hospital_lib ${HOSPITAL_SOURCES})
target_include_directories(hospital_lib PUBLIC include)

add_executable(hospital_cli cli/main.cpp)
target_link_libraries(hospital_cli PRIVATE hospital_lib)

enable_testing()

include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(hospital_tests tests/test_hospital.cpp tests/test_coverage.cpp)
target_link_libraries(hospital_tests PRIVATE hospital_lib gtest_main)

include(GoogleTest)
gtest_discover_tests(hospital_tests)
