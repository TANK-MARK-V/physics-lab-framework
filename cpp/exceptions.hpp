#pragma once

#include <stdexcept>

namespace lab_comps {

struct InvalidStateTransitionError : std::logic_error { using logic_error::logic_error; };
struct InvalidPrecisionError : std::invalid_argument { using invalid_argument::invalid_argument; };
struct LabNotReadyError : std::logic_error { using logic_error::logic_error; };
struct EmptyInputError : std::logic_error { using logic_error::logic_error; };
struct CalculationError : std::runtime_error { using runtime_error::runtime_error; };
struct CyclicDependencyError : CalculationError { using CalculationError::CalculationError; };

} // namespace lab_comps
