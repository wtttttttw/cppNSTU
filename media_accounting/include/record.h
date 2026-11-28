#pragma once

#include <cstdint>
#include <string>
#include <cstring>
#include <type_traits>

#pragma pack(push, 1)
struct FileHeader {
    char     magic[4];
    uint32_t version;       
    uint32_t recordSize;    
};
#pragma pack(pop)

static_assert(sizeof(FileHeader) == 12, "FileHeader must be 12 bytes");

// Запись носителя конфиденциальной информации (512 байт)
#pragma pack(push, 1)
struct MediaRecord {
    char     inventoryId[32];       // уникальный инвентарный номер
    int32_t  mediaType;             // 1=HDD, 2=SSD, 3=USB, 4=Optical, 5=Tape, 6=Other
    double   capacityGB;            // объём в ГБ
    int32_t  confLevel;             // 1=открытая, 2=ДСП, 3=конфиденциально, 4=секретно
    char     owner[64];             // владелец / подразделение
    char     registrationDate[11];  // YYYY-MM-DD + '\0'
    int32_t  status;                // 1=в эксплуатации, 2=на хранении, 3=уничтожен, 4=утерян
    char     note[128];             // примечание
    char     padding[512 - 32 - 4 - 8 - 4 - 64 - 11 - 4 - 128]; // выравнивание до 512
};
#pragma pack(pop)

static_assert(sizeof(MediaRecord) == 512, "MediaRecord must be exactly 512 bytes");
static_assert(std::is_trivially_copyable_v<MediaRecord>, "MediaRecord must be trivially copyable");
static_assert(std::is_trivially_copyable_v<FileHeader>, "FileHeader must be trivially copyable");

// Имена файлов
constexpr const char* MEDIA_FILE           = "media.bin";
constexpr const char* HIGH_RISK_FILE       = "high_risk_media.bin";
constexpr const char* CREDENTIALS_FILE     = "credentials.bin";
constexpr const char* TEMP_FILE            = "temp.bin";

// Вспомогательные функции
bool isValidUtf8(const std::string& text);
bool hasControlCharacters(const std::string& text);
bool parseStrictInt32(const std::string& input, int32_t& outValue);
bool parseStrictDouble(const std::string& input, double& outValue);
std::string utf8ToLower(const std::string& text);
size_t utf8DisplayLength(const std::string& text);
void printUtf8Cell(const std::string& text, size_t width);

// Проверка даты в формате YYYY-MM-DD с учётом календаря
bool isValidDateString(const std::string& date);

void clearRecord(MediaRecord* record);
void sanitizeRecordBuffers(MediaRecord* record);
void copyStringToFixedBuffer(const std::string& src, char* dest, size_t destSize, const char* fieldName);

void validateMediaRecord(const MediaRecord& record);

const char* mediaTypeToString(int32_t type);
const char* confLevelToString(int32_t level);
const char* statusToString(int32_t status);

void printTableHeader();
void printTableRow(const MediaRecord& r);
void printTableFooter(uint64_t count);
void printRecordDetails(const MediaRecord& r);
