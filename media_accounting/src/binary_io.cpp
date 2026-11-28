#include "binary_io.h"
#include "errors.h"
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

void validateSafeFilename(const std::string& filename) {
    if (filename.empty()) {
        throw FileIoError("Имя файла не может быть пустым");
    }
    if (filename.find('/') != std::string::npos ||
        filename.find('\\') != std::string::npos ||
        filename.find(':') != std::string::npos ||
        filename.find("..") != std::string::npos) {
        throw FileIoError("Попытка доступа за пределы рабочего каталога (Path Traversal запрещён)");
    }
    try {
        fs::path p = fs::weakly_canonical(fs::path(filename));
        fs::path cwd = fs::current_path();
        auto rel = fs::relative(p, cwd);
        if (rel.string().find("..") != std::string::npos) {
            throw FileIoError("Попытка доступа за пределы рабочего каталога");
        }
    } catch (const fs::filesystem_error&) {
        // если файл ещё не существует — это нормально для создания
    }
}

bool fileExistsAndRegular(const std::string& filename) {
    validateSafeFilename(filename);
    return fs::exists(filename) && fs::is_regular_file(filename);
}

FileHeader makeFileHeader() {
    FileHeader h{};
    h.magic[0] = 'M'; h.magic[1] = 'E'; h.magic[2] = 'D'; h.magic[3] = 'I';
    h.version = 1;
    h.recordSize = static_cast<uint32_t>(sizeof(MediaRecord));
    return h;
}

void validateFileHeader(const FileHeader& header) {
    if (header.magic[0] != 'M' || header.magic[1] != 'E' ||
        header.magic[2] != 'D' || header.magic[3] != 'I') {
        throw FormatError("Нарушена сигнатура бинарного файла (ожидалось MEDI)");
    }
    if (header.version != 1) {
        throw FormatError("Неподдерживаемая версия формата файла");
    }
    if (header.recordSize != sizeof(MediaRecord)) {
        throw FormatError("Несоответствие размера записи в заголовке");
    }
}

uint64_t validateRecordFile(const std::string& filename) {
    validateSafeFilename(filename);
    if (!fileExistsAndRegular(filename)) {
        throw FileIoError("Файл \"" + filename + "\" не найден");
    }
    auto fileSize = fs::file_size(filename);
    if (fileSize < sizeof(FileHeader)) {
        throw FormatError("Файл \"" + filename + "\" повреждён: слишком маленький размер");
    }
    uint64_t payload = fileSize - sizeof(FileHeader);
    if (payload % sizeof(MediaRecord) != 0) {
        throw FormatError("Файл \"" + filename + "\" повреждён: размер данных не кратен размеру записи");
    }
    std::ifstream in(filename, std::ios::binary);
    if (!in) throw FileIoError("Не удалось открыть файл \"" + filename + "\" для чтения");
    FileHeader h{};
    in.read(reinterpret_cast<char*>(&h), sizeof(h));
    if (!in) throw FormatError("Не удалось прочитать заголовок файла");
    validateFileHeader(h);
    return payload / sizeof(MediaRecord);
}

void createEmptyRecordFile(const std::string& filename) {
    validateSafeFilename(filename);
    std::ofstream out(filename, std::ios::binary | std::ios::trunc);
    if (!out) throw FileIoError("Не удалось создать файл \"" + filename + "\"");
    FileHeader h = makeFileHeader();
    out.write(reinterpret_cast<const char*>(&h), sizeof(h));
    if (!out) throw FileIoError("Ошибка записи заголовка в файл \"" + filename + "\"");
}

bool openForStreamingRead(std::ifstream& stream, const std::string& filename, uint64_t& recordCountOut) {
    recordCountOut = validateRecordFile(filename);
    stream.open(filename, std::ios::binary);
    if (!stream) throw FileIoError("Не удалось открыть файл \"" + filename + "\" для чтения");
    stream.seekg(sizeof(FileHeader), std::ios::beg);
    return true;
}

bool readNextRecord(std::ifstream& stream, MediaRecord* record) {
    if (!stream || stream.eof()) return false;
    clearRecord(record);
    stream.read(reinterpret_cast<char*>(record), sizeof(MediaRecord));
    if (stream.gcount() == 0) return false;
    if (static_cast<size_t>(stream.gcount()) != sizeof(MediaRecord)) {
        throw FormatError("Неполная запись при чтении файла");
    }
    sanitizeRecordBuffers(record);
    validateMediaRecord(*record);
    return true;
}

bool readRecordAt(std::ifstream& stream, uint64_t index, MediaRecord* record) {
    stream.clear();
    stream.seekg(static_cast<std::streamoff>(sizeof(FileHeader) + index * sizeof(MediaRecord)), std::ios::beg);
    return readNextRecord(stream, record);
}

void appendRecord(const std::string& filename, const MediaRecord& record) {
    validateSafeFilename(filename);
    validateMediaRecord(record);
    if (!fileExistsAndRegular(filename)) {
        createEmptyRecordFile(filename);
    } else {
        validateRecordFile(filename); // проверка целостности
    }
    std::ofstream out(filename, std::ios::binary | std::ios::app);
    if (!out) throw FileIoError("Не удалось открыть файл \"" + filename + "\" для дозаписи");
    out.write(reinterpret_cast<const char*>(&record), sizeof(record));
    if (!out) throw FileIoError("Ошибка записи новой структуры в файл \"" + filename + "\"");
}

void openForStreamingWrite(std::ofstream& stream, const std::string& filename) {
    validateSafeFilename(filename);
    stream.open(filename, std::ios::binary | std::ios::trunc);
    if (!stream) throw FileIoError("Не удалось открыть файл \"" + filename + "\" для записи");
    FileHeader h = makeFileHeader();
    stream.write(reinterpret_cast<const char*>(&h), sizeof(h));
    if (!stream) throw FileIoError("Ошибка записи заголовка");
}

void writeRecord(std::ofstream& stream, const MediaRecord& record) {
    validateMediaRecord(record);
    stream.write(reinterpret_cast<const char*>(&record), sizeof(record));
    if (!stream) throw FileIoError("Ошибка записи записи в файл");
}

void replaceFileAtomically(const std::string& tempFilename, const std::string& targetFilename) {
    validateSafeFilename(tempFilename);
    validateSafeFilename(targetFilename);
    std::error_code ec;
    fs::rename(tempFilename, targetFilename, ec);
    if (ec) {
        removeTempFileQuietly(tempFilename);
        throw FileIoError("Не удалось выполнить замену файла \"" + targetFilename + "\": " + ec.message());
    }
}

void removeTempFileQuietly(const std::string& tempFilename) {
    std::error_code ec;
    fs::remove(tempFilename, ec);
}
