#include "log_observer.h"

#include <memory>

int main() {
    Observed observed;

    WarningObserver console_warning;
    auto file_error = std::make_shared<ErrorObserver>("errors.log");
    FatalErrorObserver fatal("fatal.log");

    observed.addObserver(&console_warning);
    observed.addObserver(file_error);
    observed.addObserver(&fatal);

    observed.warning("Warning message");
    observed.error("Error message");
    observed.fatalError("Fatal error message");

    file_error.reset();
    observed.error("This message must not be logged by destroyed observer");

    return 0;
}