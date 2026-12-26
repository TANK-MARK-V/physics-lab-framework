#pragma once

#include "base_column.hpp"

namespace lab_comps {

class ConstantColumn final : public BaseColumn {
public:
    ConstantColumn(std::string name, std::string var, int precision, std::vector<double> data);
    std::string GetType() const override { return "constant"; }
    std::string Describe() const override;
    std::unique_ptr<BaseColumn> Clone() const override;
};

} // namespace lab_comps