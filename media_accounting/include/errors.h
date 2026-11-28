#pragma once

#include <stdexcept>
#include <string>

// Базовый класс прикладных исключений
class AppError : public std::runtime_error {
public:
    explicit AppError(const std::string& message);
    virtual ~AppError() = default;
    virtual const char* errorCategory() const noexcept;
};

class ValidationError : public AppError {
public:
    explicit ValidationError(const std::string& message);
    const char* errorCategory() const noexcept override;
};

class FileIoError : public AppError {
public:
    explicit FileIoError(const std::string& message);
    const char* errorCategory() const noexcept override;
};

class FormatError : public AppError {
public:
    explicit FormatError(const std::string& message);
    const char* errorCategory() const noexcept override;
};

class AuthError : public AppError {
public:
    explicit AuthError(const std::string& message);
    const char* errorCategory() const noexcept override;
};

void reportError(const std::string& category, const std::string& message);
void handleException(const std::exception& ex);
