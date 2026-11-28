#include "menu.h"
#include "auth.h"
#include "errors.h"
#include "record.h"
#include <iostream>
#include <limits>

#ifdef _WIN32
#include <windows.h>
#endif

void initConsoleUtf8() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

InputStatus readLineSafe(std::string& outLine) {
    outLine.clear();
    if (!std::getline(std::cin, outLine)) {
        if (std::cin.eof()) return InputStatus::EndOfFile;
        std::cin.clear();
        return InputStatus::Cancelled;
    }
    if (outLine.size() >= 3 &&
        static_cast<unsigned char>(outLine[0]) == 0xEF &&
        static_cast<unsigned char>(outLine[1]) == 0xBB &&
        static_cast<unsigned char>(outLine[2]) == 0xBF) {
        outLine.erase(0, 3);
    }
    return InputStatus::Ok;
}

InputStatus promptInt32(const std::string& prompt, int32_t minVal, int32_t maxVal,
                        const std::string& fieldName, int32_t& outValue) {
    while (true) {
        std::cout << prompt;
        std::string line;
        auto st = readLineSafe(line);
        if (st != InputStatus::Ok) return st;
        if (parseStrictInt32(line, outValue) && outValue >= minVal && outValue <= maxVal) {
            return InputStatus::Ok;
        }
        std::cout << "Ошибка в поле \"" << fieldName << "\": ожидается целое число от "
                  << minVal << " до " << maxVal << ".\n";
        bool again = false;
        if (promptYesNo("Повторить ввод поля \"" + fieldName + "\"? (д/н): ", again) != InputStatus::Ok || !again) {
            return InputStatus::Cancelled;
        }
    }
}

InputStatus promptDouble(const std::string& prompt, double minVal, double maxVal,
                         const std::string& fieldName, double& outValue) {
    while (true) {
        std::cout << prompt;
        std::string line;
        auto st = readLineSafe(line);
        if (st != InputStatus::Ok) return st;
        if (parseStrictDouble(line, outValue) && outValue >= minVal && outValue <= maxVal) {
            return InputStatus::Ok;
        }
        std::cout << "Ошибка в поле \"" << fieldName << "\": ожидается число от "
                  << minVal << " до " << maxVal << ".\n";
        bool again = false;
        if (promptYesNo("Повторить ввод поля \"" + fieldName + "\"? (д/н): ", again) != InputStatus::Ok || !again) {
            return InputStatus::Cancelled;
        }
    }
}

InputStatus promptText(const std::string& prompt, size_t maxBytes,
                       const std::string& fieldName, std::string& outText) {
    while (true) {
        std::cout << prompt;
        auto st = readLineSafe(outText);
        if (st != InputStatus::Ok) return st;
        if (outText.size() > maxBytes) {
            std::cout << "Ошибка в поле \"" << fieldName << "\": превышена длина (макс. " << maxBytes << " байт).\n";
        } else if (!isValidUtf8(outText) || hasControlCharacters(outText)) {
            std::cout << "Ошибка в поле \"" << fieldName << "\": недопустимые символы или некорректный UTF-8.\n";
        } else {
            return InputStatus::Ok;
        }
        bool again = false;
        if (promptYesNo("Повторить ввод поля \"" + fieldName + "\"? (д/н): ", again) != InputStatus::Ok || !again) {
            return InputStatus::Cancelled;
        }
    }
}

InputStatus promptDate(const std::string& prompt,
                       const std::string& fieldName, std::string& outDate) {
    while (true) {
        std::cout << prompt;
        std::string line;
        auto st = readLineSafe(line);
        if (st != InputStatus::Ok) return st;
        if (line.size() == 10 && isValidDateString(line)) {
            outDate = line;
            return InputStatus::Ok;
        }
        std::cout << "Ошибка в поле \"" << fieldName
                  << "\": введите реальную дату в формате YYYY-MM-DD (например, 2026-01-31).\n";
        bool again = false;
        if (promptYesNo("Повторить ввод поля \"" + fieldName + "\"? (д/н): ", again) != InputStatus::Ok || !again) {
            return InputStatus::Cancelled;
        }
    }
}

InputStatus promptYesNo(const std::string& prompt, bool& outAnswer) {
    while (true) {
        std::cout << prompt;
        std::string line;
        auto st = readLineSafe(line);
        if (st != InputStatus::Ok) return st;
        std::string lower = utf8ToLower(line);
        if (lower == "д" || lower == "да" || lower == "y" || lower == "yes") {
            outAnswer = true;
            return InputStatus::Ok;
        }
        if (lower == "н" || lower == "нет" || lower == "n" || lower == "no") {
            outAnswer = false;
            return InputStatus::Ok;
        }
        std::cout << "Введите «д»/«да» или «н»/«нет».\n";
    }
}

bool performInitialSetup() {
    std::cout << "Файл учётных данных не обнаружен.\n";
    std::cout << "Первичная настройка пароля администратора (минимум 6 символов).\n";
    while (true) {
        std::string pass1, pass2;
        std::cout << "Введите новый пароль: ";
        if (readLineSafe(pass1) != InputStatus::Ok) return false;
        try {
            validatePasswordPolicy(pass1);
        } catch (const std::exception& ex) {
            handleException(ex);
            continue;
        }
        std::cout << "Подтвердите новый пароль: ";
        if (readLineSafe(pass2) != InputStatus::Ok) {
            secureClearString(pass1);
            return false;
        }
        if (pass1 != pass2) {
            std::cout << "Пароли не совпадают. Повторите попытку.\n";
            secureClearString(pass1);
            secureClearString(pass2);
            continue;
        }
        try {
            registerCredentials(pass1);
            secureClearString(pass2);
            std::cout << "Пароль успешно сохранён. Доступ к системе открыт.\n";
            return true;
        } catch (const std::exception& ex) {
            handleException(ex);
            secureClearString(pass1);
            secureClearString(pass2);
            return false;
        }
    }
}

bool performLogin() {
    const int maxAttempts = 5;
    for (int attempt = 1; attempt <= maxAttempts; ++attempt) {
        std::cout << "Требуется авторизация для входа в систему.\n";
        std::cout << "Введите пароль (попытка " << attempt << " из " << maxAttempts << "): ";
        std::string password;
        if (readLineSafe(password) != InputStatus::Ok) return false;
        try {
            if (verifyCredentials(password)) {
                std::cout << "Авторизация прошла успешно.\n";
                return true;
            }
            std::cout << "Неверный пароль. Доступ запрещён.\n";
        } catch (const std::exception& ex) {
            handleException(ex);
            secureClearString(password);
            return false;
        }
    }
    std::cout << "Превышено допустимое число попыток входа. Программа будет завершена.\n";
    return false;
}

void runApplication() {
    initConsoleUtf8();
    std::cout << "============================================================\n";
    std::cout << "  Программное обеспечение для учёта носителей\n";
    std::cout << "  конфиденциальной информации (MediaAccounting)\n";
    std::cout << "============================================================\n\n";

    try {
        if (!credentialsFileExists()) {
            if (!performInitialSetup()) return;
        } else {
            if (!performLogin()) return;
        }
    } catch (const std::exception& ex) {
        handleException(ex);
        return;
    }

    while (true) {
        std::cout << "\n==================== ГЛАВНОЕ МЕНЮ ====================\n";
        std::cout << "1. Просмотр всех носителей (media.bin)\n";
        std::cout << "2. Добавить новый носитель\n";
        std::cout << "3. Изменить запись (по инвентарному номеру)\n";
        std::cout << "4. Удалить запись (по инвентарному номеру)\n";
        std::cout << "5. Поиск носителей\n";
        std::cout << "6. Сортировка и фильтрация\n";
        std::cout << "7. Отобрать высокорисковые носители (утерян / конф. ≥ 3)\n";
        std::cout << "8. Просмотр отобранных носителей (high_risk_media.bin)\n";
        std::cout << "9. Прикладная операция (суммарный объём)\n";
        std::cout << "0. Выход из программы\n";
        std::cout << "======================================================\n";
        std::cout << "Выберите пункт меню (0..9): ";

        std::string line;
        auto st = readLineSafe(line);
        if (st == InputStatus::EndOfFile) break;
        if (st != InputStatus::Ok) continue;

        int32_t cmd = -1;
        if (!parseStrictInt32(line, cmd) || cmd < 0 || cmd > 9) {
            std::cout << "Некорректная команда. Введите целое число от 0 до 9.\n";
            continue;
        }

        switch (cmd) {
            case 0:
                std::cout << "Завершение работы программы. До свидания!\n";
                return;
            case 1: handleViewMedia(); break;
            case 2: handleAddMedia(); break;
            case 3: handleEditMedia(); break;
            case 4: handleDeleteMedia(); break;
            case 5: handleSearchMedia(); break;
            case 6: handleSortAndFilter(); break;
            case 7: handleExportHighRisk(); break;
            case 8: handleViewHighRisk(); break;
            case 9: handleAppliedOperation(); break;
        }
    }
}
