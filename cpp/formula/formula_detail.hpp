#pragma once

#include <map>
#include <string>

namespace lab_comps::detail {

using Function = double (*)(double);

// Общие для парсера и вычислителя утилиты.
const std::map<std::string, Function>& Functions();
bool Letter(char c);
bool Digit(char c);

} // namespace lab_comps::detail