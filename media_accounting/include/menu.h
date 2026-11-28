#pragma once

#include "processor.h"
#include <string>

void initConsoleUtf8();

InputStatus readLineSafe(std::string& outLine);
InputStatus promptInt32(const std::string& prompt, int32_t minVal, int32_t maxVal,
                        const std::string& fieldName, int32_t& outValue);
InputStatus promptDouble(const std::string& prompt, double minVal, double maxVal,
                         const std::string& fieldName, double& outValue);
InputStatus promptText(const std::string& prompt, size_t maxBytes,
                       const std::string& fieldName, std::string& outText);
InputStatus promptDate(const std::string& prompt,
                       const std::string& fieldName, std::string& outDate);
InputStatus promptYesNo(const std::string& prompt, bool& outAnswer);

bool performInitialSetup();
bool performLogin();
void runApplication();
