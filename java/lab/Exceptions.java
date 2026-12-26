package lab;

/** Ошибки модели. Названия соответствуют ошибкам в exceptions.hpp. */
@SuppressWarnings("serial")
public final class Exceptions {
    private Exceptions() {}

    public static class InvalidStateTransitionError extends IllegalStateException {
        public InvalidStateTransitionError(String message) { super(message); }
    }

    public static class LabNotReadyError extends IllegalStateException {
        public LabNotReadyError(String message) { super(message); }
    }

    public static class EmptyInputError extends IllegalStateException {
        public EmptyInputError(String message) { super(message); }
    }

    public static class InvalidPrecisionError extends IllegalArgumentException {
        public InvalidPrecisionError(String message) { super(message); }
    }

    public static class CalculationError extends RuntimeException {
        public CalculationError(String message) { super(message); }
    }

    public static class CyclicDependencyError extends CalculationError {
        public CyclicDependencyError(String message) { super(message); }
    }
}
