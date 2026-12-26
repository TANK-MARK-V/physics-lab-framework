#pragma once

#include "base_column.hpp"

namespace lab_comps {

class InputColumn final : public BaseColumn {
public:
    using BaseColumn::BaseColumn;
    std::string GetType() const override { return "input"; }
    std::string Describe() const override;
    std::unique_ptr<BaseColumn> Clone() const override;
};

} // namespace lab_comps