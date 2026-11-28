#pragma once

#include "record.h"
#include <fstream>
#include <string>
#include <cstdint>

void validateSafeFilename(const std::string& filename);
bool fileExistsAndRegular(const std::string& filename);

FileHeader makeFileHeader();
void validateFileHeader(const FileHeader& header);

uint64_t validateRecordFile(const std::string& filename);
void createEmptyRecordFile(const std::string& filename);

bool openForStreamingRead(std::ifstream& stream, const std::string& filename, uint64_t& recordCountOut);
bool readNextRecord(std::ifstream& stream, MediaRecord* record);
bool readRecordAt(std::ifstream& stream, uint64_t index, MediaRecord* record);

void appendRecord(const std::string& filename, const MediaRecord& record);

void openForStreamingWrite(std::ofstream& stream, const std::string& filename);
void writeRecord(std::ofstream& stream, const MediaRecord& record);

void replaceFileAtomically(const std::string& tempFilename, const std::string& targetFilename);
void removeTempFileQuietly(const std::string& tempFilename);
