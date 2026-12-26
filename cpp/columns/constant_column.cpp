#include "constant_column.hpp"

#include <iostream>

namespace lab_comps {

ConstantColumn::ConstantColumn(std::string name, std::string var, int precision,
                               std::vector<double> data)
    : BaseColumn(std::move(name), std::move(var), precision) {
    SetData(std::move(data));
}

std::string ConstantColumn::Describe() const {
    return BaseColumn::Describe() + " [задано]";
}

std::unique_ptr<BaseColumn> ConstantColumn::Clone() const {
    return std::make_unique<ConstantColumn>(*this);
}

} // namespace lab_comps