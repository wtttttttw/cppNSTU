#include "errors.h"
#include <iostream>

AppError::AppError(const std::string& message) : std::runtime_error(message) {}
const char* AppError::errorCategory() const noexcept { return "Ошибка приложения"; }

ValidationError::ValidationError(const std::string& message) : AppError(message) {}
const char* ValidationError::errorCategory() const noexcept { return "Ошибка валидации"; }

FileIoError::FileIoError(const std::string& message) : AppError(message) {}
const char* FileIoError::errorCategory() const noexcept { return "Ошибка файлового ввода-вывода"; }

FormatError::FormatError(const std::string& message) : AppError(message) {}
const char* FormatError::errorCategory() const noexcept { return "Ошибка формата файла"; }

AuthError::AuthError(const std::string& message) : AppError(message) {}
const char* AuthError::errorCategory() const noexcept { return "Ошибка авторизации"; }

void reportError(const std::string& category, const std::string& message) {
    std::cerr << "[" << category << "] " << message << std::endl;
}

void handleException(const std::exception& ex) {
    if (const auto* app = dynamic_cast<const AppError*>(&ex)) {
        reportError(app->errorCategory(), app->what());
    } else {
        reportError("Необработанное исключение", ex.what());
    }
}
