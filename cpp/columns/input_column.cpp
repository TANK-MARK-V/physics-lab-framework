#include "input_column.hpp"

#include <iostream>

namespace lab_comps {

std::string InputColumn::Describe() const { return BaseColumn::Describe() + " [ввод]"; }

std::unique_ptr<BaseColumn> InputColumn::Clone() const {
    return std::make_unique<InputColumn>(*this);
}

} // namespace lab_comps