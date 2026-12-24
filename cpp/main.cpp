#include "table/table.hpp"
#include "table/table_calculator.hpp"
#include "columns/base_column.hpp"
#include "columns/input_column.hpp"
#include "columns/formula_column.hpp"
#include "columns/constant_column.hpp"
#include "exceptions.hpp"
#include "physical_quantity.hpp"
#include "calculations.hpp"
#include "demos/algorithms_demo.hpp"
#include "demos/lambdas_demo.hpp"
#include "calculation_result.hpp"

#include <iostream>
#include <memory>
#include <vector>
#include <array>
#include <span>
#include <clocale>
#include <cstdlib>
#include <map>
#include <functional>

using namespace lab_comps;

int main() {
#ifdef _WIN32
    system("chcp 65001 > nul");
#else
    setlocale(LC_ALL, "ru_RU.UTF-8");
#endif
    std::cout << "Привет, physics-lab!";
    return 0;
}