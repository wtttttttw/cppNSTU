#pragma once

#include <array>
#include <cstdint>
#include <string>

void secureZeroMemory(void* ptr, size_t size);
void secureClearString(std::string& text);

std::array<uint8_t, 32> computeSha256(const uint8_t* data, size_t length);
std::array<uint8_t, 32> computeSaltedPasswordHash(const std::array<uint8_t, 16>& salt,
                                                   const std::string& password);
std::array<uint8_t, 16> generateSalt();
bool constantTimeEquals(const std::array<uint8_t, 32>& lhs,
                        const std::array<uint8_t, 32>& rhs);

void validatePasswordPolicy(const std::string& password);
void registerCredentials(std::string& password);
bool verifyCredentials(std::string& password);

bool credentialsFileExists();
