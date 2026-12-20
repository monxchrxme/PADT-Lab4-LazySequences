#include "ui.hpp"
#include <exception>
#include <iostream>

int main() {
    try {
        AppUI app;
        app.Run();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
