cmake_minimum_required(VERSION 3.16)
project(PhysicsLab LANGUAGES CXX)

add_executable(physics_lab
    cpp/main.cpp
    cpp/lab.cpp
    cpp/columns/base_column.cpp
    cpp/columns/input_column.cpp
    cpp/columns/constant_column.cpp
    cpp/columns/formula_column.cpp
    cpp/formula/formula.cpp
    cpp/formula/formula_detail.cpp
    cpp/formula/formula_parser.cpp
    cpp/table/table.cpp
    cpp/table/table_calculator.cpp
    cpp/lab_master/console.cpp
    cpp/lab_master/console_lab_master.cpp
    cpp/lab_master/console_lab_view.cpp
    cpp/lab_master/lab_master.cpp
    cpp/lab_master/lab_storage.cpp
)

target_compile_features(physics_lab PRIVATE cxx_std_20)
set_target_properties(physics_lab PROPERTIES CXX_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(physics_lab PRIVATE /utf-8)
endif()
