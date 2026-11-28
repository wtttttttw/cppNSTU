#pragma once

#include "record.h"
#include <string>
#include <vector>
#include <cstdint>

enum class InputStatus {
    Ok,
    Cancelled,
    EndOfFile
};

bool findRecordByInventoryIdStreaming(const std::string& filename,
                                      const std::string& targetId,
                                      MediaRecord* outRecord);

uint64_t exportHighRiskStreaming(const std::string& source,
                                 const std::string& dest);

std::vector<MediaRecord> loadAllRecordsVector(const std::string& filename);

void rewriteStreamingWithReplacement(const std::string& targetId,
                                     const MediaRecord* replacement); // nullptr = delete

InputStatus handleViewMedia();
InputStatus handleViewHighRisk();
InputStatus handleAddMedia();
InputStatus handleEditMedia();
InputStatus handleDeleteMedia();
InputStatus handleSearchMedia();
InputStatus handleSortAndFilter();
InputStatus handleExportHighRisk();
InputStatus handleAppliedOperation(); // подсчёт суммарного объёма
