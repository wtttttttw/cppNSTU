#include "record.h"
#include "errors.h"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>

bool isValidUtf8(const std::string& text) {
    size_t i = 0;
    while (i < text.size()) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c <= 0x7F) {
            ++i;
        } else if ((c >> 5) == 0x6) { // 110xxxxx
            if (i + 1 >= text.size()) return false;
            unsigned char c1 = static_cast<unsigned char>(text[i + 1]);
            if ((c1 >> 6) != 0x2) return false;
            i += 2;
        } else if ((c >> 4) == 0xE) { // 1110xxxx
            if (i + 2 >= text.size()) return false;
            unsigned char c1 = static_cast<unsigned char>(text[i + 1]);
            unsigned char c2 = static_cast<unsigned char>(text[i + 2]);
            if ((c1 >> 6) != 0x2 || (c2 >> 6) != 0x2) return false;
            i += 3;
        } else if ((c >> 3) == 0x1E) { // 11110xxx
            if (i + 3 >= text.size()) return false;
            unsigned char c1 = static_cast<unsigned char>(text[i + 1]);
            unsigned char c2 = static_cast<unsigned char>(text[i + 2]);
            unsigned char c3 = static_cast<unsigned char>(text[i + 3]);
            if ((c1 >> 6) != 0x2 || (c2 >> 6) != 0x2 || (c3 >> 6) != 0x2) return false;
            i += 4;
        } else {
            return false;
        }
    }
    return true;
}

bool hasControlCharacters(const std::string& text) {
    for (unsigned char c : text) {
        if (c < 0x20 || c == 0x7F) return true;
    }
    for (size_t i = 0; i + 1 < text.size(); ++i) {
        if (static_cast<unsigned char>(text[i]) == 0xC2 &&
            static_cast<unsigned char>(text[i + 1]) >= 0x80 &&
            static_cast<unsigned char>(text[i + 1]) <= 0x9F) {
            return true;
        }
    }
    return false;
}

bool parseStrictInt32(const std::string& input, int32_t& outValue) {
    if (input.empty()) return false;
    int64_t tmp = 0;
    auto [ptr, ec] = std::from_chars(input.data(), input.data() + input.size(), tmp);
    if (ec != std::errc{} || ptr != input.data() + input.size()) return false;
    if (tmp < INT32_MIN || tmp > INT32_MAX) return false;
    outValue = static_cast<int32_t>(tmp);
    return true;
}

bool parseStrictDouble(const std::string& input, double& outValue) {
    if (input.empty()) return false;
    try {
        size_t idx = 0;
        double v = std::stod(input, &idx);
        if (idx != input.size()) return false;
        if (!std::isfinite(v)) return false;
        outValue = v;
        return true;
    } catch (...) {
        return false;
    }
}

bool isValidDateString(const std::string& date) {
    if (date.size() != 10) return false;
    if (date[4] != '-' || date[7] != '-') return false;

    auto isDigit = [](char ch) { return ch >= '0' && ch <= '9'; };
    for (size_t i = 0; i < date.size(); ++i) {
        if (i == 4 || i == 7) continue;
        if (!isDigit(date[i])) return false;
    }

    int year  = (date[0] - '0') * 1000 + (date[1] - '0') * 100
              + (date[2] - '0') * 10   + (date[3] - '0');
    int month = (date[5] - '0') * 10 + (date[6] - '0');
    int day   = (date[8] - '0') * 10 + (date[9] - '0');

    if (year < 1900 || year > 9999) return false;
    if (month < 1 || month > 12) return false;
    if (day < 1 || day > 31) return false;

    static const int daysInMonth[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int maxDay = daysInMonth[month - 1];
    if (month == 2) {
        bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        if (leap) maxDay = 29;
    }
    return day <= maxDay;
}

std::string utf8ToLower(const std::string& text) {
    std::string result;
    result.reserve(text.size());
    size_t i = 0;
    while (i < text.size()) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c <= 0x7F) {
            result.push_back(static_cast<char>(std::tolower(c)));
            ++i;
        } else if ((c >> 5) == 0x6) {
            result.push_back(text[i]);
            result.push_back(text[i + 1]);
            i += 2;
        } else if ((c >> 4) == 0xE) {
            unsigned char c1 = static_cast<unsigned char>(text[i + 1]);
            if (c == 0xD0 && c1 >= 0x90 && c1 <= 0x9F) {
                result.push_back(static_cast<char>(0xD0));
                result.push_back(static_cast<char>(c1 + 0x20));
            } else if (c == 0xD0 && c1 >= 0xA0 && c1 <= 0xAF) {
                result.push_back(static_cast<char>(0xD1));
                result.push_back(static_cast<char>(c1 - 0x20));
            } else if (c == 0xD0 && c1 == 0x81) { // Ё
                result.push_back(static_cast<char>(0xD1));
                result.push_back(static_cast<char>(0x91));
            } else {
                result.push_back(text[i]);
                result.push_back(text[i + 1]);
                result.push_back(text[i + 2]);
            }
            i += 3;
        } else if ((c >> 3) == 0x1E) {
            result.push_back(text[i]);
            result.push_back(text[i + 1]);
            result.push_back(text[i + 2]);
            result.push_back(text[i + 3]);
            i += 4;
        } else {
            result.push_back(text[i++]);
        }
    }
    return result;
}

size_t utf8DisplayLength(const std::string& text) {
    size_t len = 0;
    size_t i = 0;
    while (i < text.size()) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c <= 0x7F) { ++i; ++len; }
        else if ((c >> 5) == 0x6) { i += 2; ++len; }
        else if ((c >> 4) == 0xE) { i += 3; ++len; }
        else if ((c >> 3) == 0x1E) { i += 4; ++len; }
        else { ++i; ++len; }
    }
    return len;
}

void printUtf8Cell(const std::string& text, size_t width) {
    size_t disp = utf8DisplayLength(text);
    if (disp <= width) {
        std::cout << text;
        for (size_t i = disp; i < width; ++i) std::cout << ' ';
    } else {
        size_t i = 0, count = 0;
        while (i < text.size() && count < width - 1) {
            unsigned char c = static_cast<unsigned char>(text[i]);
            if (c <= 0x7F) { std::cout << text[i]; ++i; ++count; }
            else if ((c >> 5) == 0x6) { std::cout << text[i] << text[i+1]; i += 2; ++count; }
            else if ((c >> 4) == 0xE) { std::cout << text[i] << text[i+1] << text[i+2]; i += 3; ++count; }
            else { std::cout << text[i]; ++i; ++count; }
        }
        std::cout << '~';
        for (size_t j = count + 1; j < width; ++j) std::cout << ' ';
    }
}

void clearRecord(MediaRecord* record) {
    if (record) std::memset(record, 0, sizeof(MediaRecord));
}

void sanitizeRecordBuffers(MediaRecord* record) {
    if (!record) return;
    record->inventoryId[sizeof(record->inventoryId) - 1] = '\0';
    record->owner[sizeof(record->owner) - 1] = '\0';
    record->registrationDate[sizeof(record->registrationDate) - 1] = '\0';
    record->note[sizeof(record->note) - 1] = '\0';
}

void copyStringToFixedBuffer(const std::string& src, char* dest, size_t destSize, const char* fieldName) {
    if (src.size() >= destSize) {
        throw ValidationError(std::string("Поле \"") + fieldName + "\": превышена максимальная длина");
    }
    if (!isValidUtf8(src) || hasControlCharacters(src)) {
        throw ValidationError(std::string("Поле \"") + fieldName + "\": недопустимые символы или некорректный UTF-8");
    }
    std::memset(dest, 0, destSize);
    std::memcpy(dest, src.data(), src.size());
}

void validateMediaRecord(const MediaRecord& record) {
    if (record.inventoryId[0] == '\0') {
        throw ValidationError("Инвентарный номер не может быть пустым");
    }
    if (record.mediaType < 1 || record.mediaType > 6) {
        throw ValidationError("Тип носителя должен быть в диапазоне 1..6");
    }
    if (!(record.capacityGB > 0.0) || !std::isfinite(record.capacityGB)) {
        throw ValidationError("Объём должен быть положительным числом");
    }
    if (record.confLevel < 1 || record.confLevel > 4) {
        throw ValidationError("Уровень конфиденциальности должен быть в диапазоне 1..4");
    }
    if (record.owner[0] == '\0') {
        throw ValidationError("Владелец не может быть пустым");
    }
    if (!isValidDateString(record.registrationDate)) {
        throw ValidationError("Дата должна быть реальной датой в формате YYYY-MM-DD");
    }
    if (record.status < 1 || record.status > 4) {
        throw ValidationError("Статус должен быть в диапазоне 1..4");
    }
}

const char* mediaTypeToString(int32_t type) {
    switch (type) {
        case 1: return "HDD";
        case 2: return "SSD";
        case 3: return "USB";
        case 4: return "Optical";
        case 5: return "Tape";
        case 6: return "Other";
        default: return "?";
    }
}

const char* confLevelToString(int32_t level) {
    switch (level) {
        case 1: return "Открытая";
        case 2: return "ДСП";
        case 3: return "Конфиденц.";
        case 4: return "Секретно";
        default: return "?";
    }
}

const char* statusToString(int32_t status) {
    switch (status) {
        case 1: return "В эксплуат.";
        case 2: return "На хранении";
        case 3: return "Уничтожен";
        case 4: return "Утерян";
        default: return "?";
    }
}

void printTableHeader() {
    std::cout << "------------------------------------------------------------------------------------------------------------------------\n";
    std::cout << "| ";
    printUtf8Cell("Инв.№", 14); std::cout << " | ";
    printUtf8Cell("Тип", 8); std::cout << " | ";
    printUtf8Cell("Объём,ГБ", 10); std::cout << " | ";
    printUtf8Cell("Уровень", 11); std::cout << " | ";
    printUtf8Cell("Владелец", 18); std::cout << " | ";
    printUtf8Cell("Дата", 10); std::cout << " | ";
    printUtf8Cell("Статус", 12); std::cout << " |\n";
    std::cout << "------------------------------------------------------------------------------------------------------------------------\n";
}

void printTableRow(const MediaRecord& r) {
    std::cout << "| ";
    printUtf8Cell(r.inventoryId, 14); std::cout << " | ";
    printUtf8Cell(mediaTypeToString(r.mediaType), 8); std::cout << " | ";
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(1) << r.capacityGB;
        printUtf8Cell(oss.str(), 10);
    }
    std::cout << " | ";
    printUtf8Cell(confLevelToString(r.confLevel), 11); std::cout << " | ";
    printUtf8Cell(r.owner, 18); std::cout << " | ";
    printUtf8Cell(r.registrationDate, 10); std::cout << " | ";
    printUtf8Cell(statusToString(r.status), 12); std::cout << " |\n";
}

void printTableFooter(uint64_t count) {
    std::cout << "------------------------------------------------------------------------------------------------------------------------\n";
    std::cout << "Всего записей: " << count << "\n";
}

void printRecordDetails(const MediaRecord& r) {
    std::cout << "\n=== Карточка носителя ===\n";
    std::cout << "Инвентарный номер : " << r.inventoryId << "\n";
    std::cout << "Тип носителя      : " << mediaTypeToString(r.mediaType) << " (" << r.mediaType << ")\n";
    std::cout << "Объём             : " << std::fixed << std::setprecision(2) << r.capacityGB << " ГБ\n";
    std::cout << "Уровень конф.     : " << confLevelToString(r.confLevel) << " (" << r.confLevel << ")\n";
    std::cout << "Владелец          : " << r.owner << "\n";
    std::cout << "Дата постановки   : " << r.registrationDate << "\n";
    std::cout << "Статус            : " << statusToString(r.status) << " (" << r.status << ")\n";
    std::cout << "Примечание        : " << r.note << "\n";
    std::cout << "=========================\n";
}
