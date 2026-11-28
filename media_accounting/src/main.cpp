#include "menu.h"
#include "errors.h"
#include <iostream>

int main() {
    try {
        runApplication();
        return 0;
    } catch (const std::exception& ex) {
        handleException(ex);
        return 1;
    } catch (...) {
        std::cerr << "[Критическая ошибка] Неизвестное исключение\n";
        return 1;
    }
}
