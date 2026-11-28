#include "processor.h"
#include "binary_io.h"
#include "menu.h"
#include "errors.h"
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <vector>

bool findRecordByInventoryIdStreaming(const std::string& filename,
                                      const std::string& targetId,
                                      MediaRecord* outRecord) {
    if (!fileExistsAndRegular(filename)) return false;
    uint64_t count = 0;
    std::ifstream in;
    openForStreamingRead(in, filename, count);
    MediaRecord rec{};
    while (readNextRecord(in, &rec)) {
        if (std::string(rec.inventoryId) == targetId) {
            *outRecord = rec;
            return true;
        }
    }
    return false;
}

uint64_t exportHighRiskStreaming(const std::string& source, const std::string& dest) {
    if (!fileExistsAndRegular(source)) {
        throw FileIoError("Исходный файл \"" + source + "\" не найден");
    }
    uint64_t total = 0;
    std::ifstream in;
    openForStreamingRead(in, source, total);

    std::ofstream out;
    openForStreamingWrite(out, TEMP_FILE);

    uint64_t exported = 0;
    MediaRecord rec{};
    while (readNextRecord(in, &rec)) {
        if (rec.status == 4 || rec.confLevel >= 3) {
            writeRecord(out, rec);
            ++exported;
        }
    }
    out.close();
    replaceFileAtomically(TEMP_FILE, dest);
    return exported;
}

std::vector<MediaRecord> loadAllRecordsVector(const std::string& filename) {
    std::vector<MediaRecord> result;
    if (!fileExistsAndRegular(filename)) return result;
    uint64_t count = 0;
    std::ifstream in;
    openForStreamingRead(in, filename, count);
    result.reserve(static_cast<size_t>(count));
    MediaRecord rec{};
    while (readNextRecord(in, &rec)) {
        result.push_back(rec);
    }
    return result;
}

void rewriteStreamingWithReplacement(const std::string& targetId,
                                     const MediaRecord* replacement) {
    if (!fileExistsAndRegular(MEDIA_FILE)) {
        throw FileIoError("Файл \"" + std::string(MEDIA_FILE) + "\" не найден");
    }
    uint64_t count = 0;
    std::ifstream in;
    openForStreamingRead(in, MEDIA_FILE, count);

    std::ofstream out;
    openForStreamingWrite(out, TEMP_FILE);

    bool found = false;
    MediaRecord rec{};
    while (readNextRecord(in, &rec)) {
        if (std::string(rec.inventoryId) == targetId) {
            found = true;
            if (replacement) {
                writeRecord(out, *replacement);
            }
            // иначе пропускаем (удаление)
        } else {
            writeRecord(out, rec);
        }
    }
    out.close();
    if (!found) {
        removeTempFileQuietly(TEMP_FILE);
        throw ValidationError("Запись с инвентарным номером \"" + targetId + "\" не найдена");
    }
    replaceFileAtomically(TEMP_FILE, MEDIA_FILE);
}

InputStatus handleViewMedia() {
    try {
        if (!fileExistsAndRegular(MEDIA_FILE)) {
            std::cout << "Файл записей пуст (файл ещё не создан).\n";
            return InputStatus::Ok;
        }
        uint64_t count = validateRecordFile(MEDIA_FILE);
        if (count == 0) {
            std::cout << "Файл записей пуст\n";
            return InputStatus::Ok;
        }
        std::ifstream in;
        openForStreamingRead(in, MEDIA_FILE, count);
        printTableHeader();
        MediaRecord rec{};
        uint64_t shown = 0;
        while (readNextRecord(in, &rec)) {
            printTableRow(rec);
            ++shown;
        }
        printTableFooter(shown);
    } catch (const std::exception& ex) {
        handleException(ex);
    }
    return InputStatus::Ok;
}

InputStatus handleViewHighRisk() {
    try {
        if (!fileExistsAndRegular(HIGH_RISK_FILE)) {
            std::cout << "Файл \"" << HIGH_RISK_FILE << "\" ещё не сформирован. Сначала выполните отбор записей.\n";
            return InputStatus::Ok;
        }
        uint64_t count = validateRecordFile(HIGH_RISK_FILE);
        if (count == 0) {
            std::cout << "Файл отобранных записей пуст\n";
            return InputStatus::Ok;
        }
        std::ifstream in;
        openForStreamingRead(in, HIGH_RISK_FILE, count);
        printTableHeader();
        MediaRecord rec{};
        uint64_t shown = 0;
        while (readNextRecord(in, &rec)) {
            printTableRow(rec);
            ++shown;
        }
        printTableFooter(shown);
    } catch (const std::exception& ex) {
        handleException(ex);
    }
    return InputStatus::Ok;
}

InputStatus handleAddMedia() {
    try {
        MediaRecord rec{};
        clearRecord(&rec);

        std::string id, owner, date, note;
        int32_t type = 0, level = 0, status = 0;
        double capacity = 0.0;

        if (promptText("Введите инвентарный номер (1..31 символ, напр. INV-2026-001): ", 31, "inventoryId", id) != InputStatus::Ok)
            return InputStatus::Cancelled;
        // проверка уникальности
        MediaRecord existing{};
        if (findRecordByInventoryIdStreaming(MEDIA_FILE, id, &existing)) {
            throw ValidationError("Запись с таким инвентарным номером уже существует");
        }
        copyStringToFixedBuffer(id, rec.inventoryId, sizeof(rec.inventoryId), "inventoryId");

        if (promptInt32("Тип носителя (1=HDD, 2=SSD, 3=USB, 4=Optical, 5=Tape, 6=Other): ", 1, 6, "mediaType", type) != InputStatus::Ok)
            return InputStatus::Cancelled;
        rec.mediaType = type;

        if (promptDouble("Объём в ГБ (положительное число): ", 0.001, 1e9, "capacityGB", capacity) != InputStatus::Ok)
            return InputStatus::Cancelled;
        rec.capacityGB = capacity;

        if (promptInt32("Уровень конфиденциальности (1=открытая, 2=ДСП, 3=конфиденциально, 4=секретно): ", 1, 4, "confLevel", level) != InputStatus::Ok)
            return InputStatus::Cancelled;
        rec.confLevel = level;

        if (promptText("Владелец / подразделение (1..63 символа): ", 63, "owner", owner) != InputStatus::Ok)
            return InputStatus::Cancelled;
        copyStringToFixedBuffer(owner, rec.owner, sizeof(rec.owner), "owner");

        if (promptText("Дата постановки на учёт (YYYY-MM-DD): ", 10, "registrationDate", date) != InputStatus::Ok)
            return InputStatus::Cancelled;
        copyStringToFixedBuffer(date, rec.registrationDate, sizeof(rec.registrationDate), "registrationDate");

        if (promptInt32("Статус (1=в эксплуатации, 2=на хранении, 3=уничтожен, 4=утерян): ", 1, 4, "status", status) != InputStatus::Ok)
            return InputStatus::Cancelled;
        rec.status = status;

        if (promptText("Примечание (можно пустое, до 127 символов): ", 127, "note", note) != InputStatus::Ok)
            return InputStatus::Cancelled;
        if (!note.empty()) {
            copyStringToFixedBuffer(note, rec.note, sizeof(rec.note), "note");
        }

        validateMediaRecord(rec);
        appendRecord(MEDIA_FILE, rec);
        std::cout << "Носитель с инвентарным номером \"" << rec.inventoryId << "\" успешно добавлен в базу.\n";
    } catch (const std::exception& ex) {
        handleException(ex);
    }
    return InputStatus::Ok;
}

InputStatus handleEditMedia() {
    try {
        std::string id;
        if (promptText("Введите инвентарный номер для редактирования: ", 31, "inventoryId", id) != InputStatus::Ok)
            return InputStatus::Cancelled;

        MediaRecord rec{};
        if (!findRecordByInventoryIdStreaming(MEDIA_FILE, id, &rec)) {
            std::cout << "Запись с инвентарным номером \"" << id << "\" не найдена.\n";
            return InputStatus::Ok;
        }
        printRecordDetails(rec);

        bool confirm = false;
        if (promptYesNo("Вы действительно хотите изменить эту запись? (д/н): ", confirm) != InputStatus::Ok || !confirm) {
            std::cout << "Редактирование отменено. Исходный файл не изменён.\n";
            return InputStatus::Ok;
        }

        // редактируем все поля (упрощённо)
        std::string owner, date, note;
        int32_t type = 0, level = 0, status = 0;
        double capacity = 0.0;

        if (promptInt32("Новый тип носителя (1..6): ", 1, 6, "mediaType", type) != InputStatus::Ok) return InputStatus::Cancelled;
        rec.mediaType = type;
        if (promptDouble("Новый объём в ГБ: ", 0.001, 1e9, "capacityGB", capacity) != InputStatus::Ok) return InputStatus::Cancelled;
        rec.capacityGB = capacity;
        if (promptInt32("Новый уровень конфиденциальности (1..4): ", 1, 4, "confLevel", level) != InputStatus::Ok) return InputStatus::Cancelled;
        rec.confLevel = level;
        if (promptText("Новый владелец: ", 63, "owner", owner) != InputStatus::Ok) return InputStatus::Cancelled;
        copyStringToFixedBuffer(owner, rec.owner, sizeof(rec.owner), "owner");
        if (promptText("Новая дата (YYYY-MM-DD): ", 10, "registrationDate", date) != InputStatus::Ok) return InputStatus::Cancelled;
        copyStringToFixedBuffer(date, rec.registrationDate, sizeof(rec.registrationDate), "registrationDate");
        if (promptInt32("Новый статус (1..4): ", 1, 4, "status", status) != InputStatus::Ok) return InputStatus::Cancelled;
        rec.status = status;
        if (promptText("Новое примечание: ", 127, "note", note) != InputStatus::Ok) return InputStatus::Cancelled;
        std::memset(rec.note, 0, sizeof(rec.note));
        if (!note.empty()) {
            copyStringToFixedBuffer(note, rec.note, sizeof(rec.note), "note");
        }

        // inventoryId остаётся прежним (уже в rec)
        validateMediaRecord(rec);
        rewriteStreamingWithReplacement(id, &rec);
        std::cout << "Запись \"" << id << "\" успешно обновлена.\n";
    } catch (const std::exception& ex) {
        handleException(ex);
    }
    return InputStatus::Ok;
}

InputStatus handleDeleteMedia() {
    try {
        std::string id;
        if (promptText("Введите инвентарный номер для удаления: ", 31, "inventoryId", id) != InputStatus::Ok)
            return InputStatus::Cancelled;

        MediaRecord rec{};
        if (!findRecordByInventoryIdStreaming(MEDIA_FILE, id, &rec)) {
            std::cout << "Запись с инвентарным номером \"" << id << "\" не найдена.\n";
            return InputStatus::Ok;
        }
        printRecordDetails(rec);

        bool confirm = false;
        if (promptYesNo("Вы действительно хотите удалить эту запись? (д/н): ", confirm) != InputStatus::Ok || !confirm) {
            std::cout << "Удаление отменено. Исходный файл не изменён.\n";
            return InputStatus::Ok;
        }
        rewriteStreamingWithReplacement(id, nullptr);
        std::cout << "Запись \"" << id << "\" успешно удалена.\n";
    } catch (const std::exception& ex) {
        handleException(ex);
    }
    return InputStatus::Ok;
}

InputStatus handleSearchMedia() {
    try {
        std::cout << "1. Поиск по точному инвентарному номеру\n";
        std::cout << "2. Поиск по подстроке в поле «Владелец»\n";
        int32_t mode = 0;
        if (promptInt32("Выберите режим поиска (1..2): ", 1, 2, "mode", mode) != InputStatus::Ok)
            return InputStatus::Cancelled;

        if (mode == 1) {
            std::string id;
            if (promptText("Введите инвентарный номер: ", 31, "inventoryId", id) != InputStatus::Ok)
                return InputStatus::Cancelled;
            MediaRecord rec{};
            if (findRecordByInventoryIdStreaming(MEDIA_FILE, id, &rec)) {
                printRecordDetails(rec);
            } else {
                std::cout << "Запись с инвентарным номером \"" << id << "\" не найдена.\n";
            }
        } else {
            std::string substr;
            if (promptText("Введите подстроку для поиска в поле «Владелец»: ", 63, "owner", substr) != InputStatus::Ok)
                return InputStatus::Cancelled;
            std::string lowerSub = utf8ToLower(substr);
            if (!fileExistsAndRegular(MEDIA_FILE)) {
                std::cout << "Файл записей пуст.\n";
                return InputStatus::Ok;
            }
            uint64_t count = 0;
            std::ifstream in;
            openForStreamingRead(in, MEDIA_FILE, count);
            printTableHeader();
            MediaRecord rec{};
            uint64_t found = 0;
            while (readNextRecord(in, &rec)) {
                std::string ownerLower = utf8ToLower(rec.owner);
                if (ownerLower.find(lowerSub) != std::string::npos) {
                    printTableRow(rec);
                    ++found;
                }
            }
            if (found == 0) {
                std::cout << "Записи по запросу \"" << substr << "\" не найдены.\n";
            } else {
                printTableFooter(found);
            }
        }
    } catch (const std::exception& ex) {
        handleException(ex);
    }
    return InputStatus::Ok;
}

InputStatus handleSortAndFilter() {
    try {
        auto records = loadAllRecordsVector(MEDIA_FILE);
        if (records.empty()) {
            std::cout << "Файл записей пуст.\n";
            return InputStatus::Ok;
        }

        std::cout << "1. Сортировка\n2. Фильтрация\n";
        int32_t mode = 0;
        if (promptInt32("Выберите операцию (1..2): ", 1, 2, "mode", mode) != InputStatus::Ok)
            return InputStatus::Cancelled;

        if (mode == 1) {
            std::cout << "Поле: 1=Инв.№  2=Тип  3=Объём  4=Уровень  5=Владелец  6=Статус\n";
            int32_t field = 0, dir = 0;
            if (promptInt32("Поле (1..6): ", 1, 6, "field", field) != InputStatus::Ok) return InputStatus::Cancelled;
            if (promptInt32("Направление (1=возр., 2=убыв.): ", 1, 2, "dir", dir) != InputStatus::Ok) return InputStatus::Cancelled;

            std::sort(records.begin(), records.end(),
                [field, dir](const MediaRecord& a, const MediaRecord& b) {
                    bool less = false;
                    switch (field) {
                        case 1: less = std::string(a.inventoryId) < std::string(b.inventoryId); break;
                        case 2: less = a.mediaType < b.mediaType; break;
                        case 3: less = a.capacityGB < b.capacityGB; break;
                        case 4: less = a.confLevel < b.confLevel; break;
                        case 5: less = utf8ToLower(a.owner) < utf8ToLower(b.owner); break;
                        case 6: less = a.status < b.status; break;
                    }
                    return dir == 1 ? less : !less;
                });
        } else {
            std::cout << "Условие: 1=по уровню конф.  2=по статусу  3=по минимальному объёму\n";
            int32_t cond = 0;
            if (promptInt32("Условие (1..3): ", 1, 3, "cond", cond) != InputStatus::Ok) return InputStatus::Cancelled;
            std::vector<MediaRecord> filtered;
            if (cond == 1) {
                int32_t lvl = 0;
                if (promptInt32("Уровень (1..4): ", 1, 4, "level", lvl) != InputStatus::Ok) return InputStatus::Cancelled;
                for (const auto& r : records) if (r.confLevel == lvl) filtered.push_back(r);
            } else if (cond == 2) {
                int32_t st = 0;
                if (promptInt32("Статус (1..4): ", 1, 4, "status", st) != InputStatus::Ok) return InputStatus::Cancelled;
                for (const auto& r : records) if (r.status == st) filtered.push_back(r);
            } else {
                double minCap = 0;
                if (promptDouble("Минимальный объём, ГБ: ", 0.0, 1e9, "capacity", minCap) != InputStatus::Ok) return InputStatus::Cancelled;
                for (const auto& r : records) if (r.capacityGB >= minCap) filtered.push_back(r);
            }
            records = std::move(filtered);
        }

        if (records.empty()) {
            std::cout << "Подходящие записи не найдены.\n";
        } else {
            printTableHeader();
            for (const auto& r : records) printTableRow(r);
            printTableFooter(records.size());
        }
    } catch (const std::exception& ex) {
        handleException(ex);
    }
    return InputStatus::Ok;
}

InputStatus handleExportHighRisk() {
    try {
        if (!fileExistsAndRegular(MEDIA_FILE)) {
            std::cout << "Исходный файл записей отсутствует.\n";
            return InputStatus::Ok;
        }
        uint64_t n = exportHighRiskStreaming(MEDIA_FILE, HIGH_RISK_FILE);
        std::cout << "Отбор завершён. В файл \"" << HIGH_RISK_FILE
                  << "\" записано носителей со статусом «утерян» или уровнем конф. ≥ 3: " << n << ".\n";
    } catch (const std::exception& ex) {
        handleException(ex);
    }
    return InputStatus::Ok;
}

InputStatus handleAppliedOperation() {
    try {
        auto records = loadAllRecordsVector(MEDIA_FILE);
        if (records.empty()) {
            std::cout << "Файл записей пуст.\n";
            return InputStatus::Ok;
        }
        std::cout << "Прикладная операция: подсчёт суммарного объёма\n";
        std::cout << "1. По уровню конфиденциальности\n";
        std::cout << "2. По статусу «утерян»\n";
        int32_t mode = 0;
        if (promptInt32("Выберите (1..2): ", 1, 2, "mode", mode) != InputStatus::Ok)
            return InputStatus::Cancelled;

        double total = 0.0;
        uint64_t cnt = 0;
        if (mode == 1) {
            int32_t lvl = 0;
            if (promptInt32("Уровень (1..4): ", 1, 4, "level", lvl) != InputStatus::Ok) return InputStatus::Cancelled;
            printTableHeader();
            for (const auto& r : records) {
                if (r.confLevel == lvl) {
                    printTableRow(r);
                    total += r.capacityGB;
                    ++cnt;
                }
            }
            if (cnt == 0) {
                std::cout << "Нет носителей с выбранным уровнем.\n";
            } else {
                printTableFooter(cnt);
                std::cout << "Суммарный объём: " << std::fixed << std::setprecision(2) << total << " ГБ\n";
            }
        } else {
            printTableHeader();
            for (const auto& r : records) {
                if (r.status == 4) {
                    printTableRow(r);
                    total += r.capacityGB;
                    ++cnt;
                }
            }
            if (cnt == 0) {
                std::cout << "Нет утерянных носителей.\n";
            } else {
                printTableFooter(cnt);
                std::cout << "Суммарный объём утерянных носителей: " << std::fixed << std::setprecision(2) << total << " ГБ\n";
            }
        }
    } catch (const std::exception& ex) {
        handleException(ex);
    }
    return InputStatus::Ok;
}
