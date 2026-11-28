#include "auth.h"
#include "errors.h"
#include "binary_io.h"
#include <cstring>
#include <fstream>
#include <random>
#include <chrono>
#include <filesystem>

namespace {

// Собственная реализация SHA-256 (FIPS 180-4)
constexpr uint32_t K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

inline uint32_t rotr(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }
inline uint32_t ch(uint32_t x, uint32_t y, uint32_t z) { return (x & y) ^ (~x & z); }
inline uint32_t maj(uint32_t x, uint32_t y, uint32_t z) { return (x & y) ^ (x & z) ^ (y & z); }
inline uint32_t sigma0(uint32_t x) { return rotr(x, 2) ^ rotr(x, 13) ^ rotr(x, 22); }
inline uint32_t sigma1(uint32_t x) { return rotr(x, 6) ^ rotr(x, 11) ^ rotr(x, 25); }
inline uint32_t gamma0(uint32_t x) { return rotr(x, 7) ^ rotr(x, 18) ^ (x >> 3); }
inline uint32_t gamma1(uint32_t x) { return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10); }

} // namespace

void secureZeroMemory(void* ptr, size_t size) {
    volatile uint8_t* p = static_cast<volatile uint8_t*>(ptr);
    while (size--) *p++ = 0;
}

void secureClearString(std::string& text) {
    if (!text.empty()) {
        secureZeroMemory(text.data(), text.size());
        text.clear();
    }
}

std::array<uint8_t, 32> computeSha256(const uint8_t* data, size_t length) {
    uint32_t h[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };

    size_t bitLen = length * 8;
    size_t paddedLen = ((length + 8) / 64 + 1) * 64;
    std::vector<uint8_t> msg(paddedLen, 0);
    std::memcpy(msg.data(), data, length);
    msg[length] = 0x80;
    // длина в битах big-endian в последних 8 байтах
    for (int i = 0; i < 8; ++i) {
        msg[paddedLen - 1 - i] = static_cast<uint8_t>((bitLen >> (8 * i)) & 0xFF);
    }

    for (size_t offset = 0; offset < paddedLen; offset += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(msg[offset + i*4]) << 24) |
                   (static_cast<uint32_t>(msg[offset + i*4 + 1]) << 16) |
                   (static_cast<uint32_t>(msg[offset + i*4 + 2]) << 8) |
                   (static_cast<uint32_t>(msg[offset + i*4 + 3]));
        }
        for (int i = 16; i < 64; ++i) {
            w[i] = gamma1(w[i-2]) + w[i-7] + gamma0(w[i-15]) + w[i-16];
        }

        uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
        uint32_t e = h[4], f = h[5], g = h[6], hh = h[7];

        for (int i = 0; i < 64; ++i) {
            uint32_t t1 = hh + sigma1(e) + ch(e, f, g) + K[i] + w[i];
            uint32_t t2 = sigma0(a) + maj(a, b, c);
            hh = g; g = f; f = e; e = d + t1;
            d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    std::array<uint8_t, 32> digest{};
    for (int i = 0; i < 8; ++i) {
        digest[i*4]     = static_cast<uint8_t>((h[i] >> 24) & 0xFF);
        digest[i*4 + 1] = static_cast<uint8_t>((h[i] >> 16) & 0xFF);
        digest[i*4 + 2] = static_cast<uint8_t>((h[i] >> 8) & 0xFF);
        digest[i*4 + 3] = static_cast<uint8_t>(h[i] & 0xFF);
    }
    secureZeroMemory(msg.data(), msg.size());
    return digest;
}

std::array<uint8_t, 32> computeSaltedPasswordHash(const std::array<uint8_t, 16>& salt,
                                                   const std::string& password) {
    std::vector<uint8_t> buf(salt.size() + password.size());
    std::memcpy(buf.data(), salt.data(), salt.size());
    std::memcpy(buf.data() + salt.size(), password.data(), password.size());
    auto hash = computeSha256(buf.data(), buf.size());
    secureZeroMemory(buf.data(), buf.size());
    return hash;
}

std::array<uint8_t, 16> generateSalt() {
    std::array<uint8_t, 16> salt{};
    std::random_device rd;
    std::mt19937_64 gen(rd() ^ std::chrono::high_resolution_clock::now().time_since_epoch().count());
    std::uniform_int_distribution<int> dist(0, 255);
    for (auto& b : salt) b = static_cast<uint8_t>(dist(gen));
    return salt;
}

bool constantTimeEquals(const std::array<uint8_t, 32>& lhs,
                        const std::array<uint8_t, 32>& rhs) {
    uint8_t diff = 0;
    for (size_t i = 0; i < 32; ++i) {
        diff |= static_cast<uint8_t>(lhs[i] ^ rhs[i]);
    }
    return diff == 0;
}

void validatePasswordPolicy(const std::string& password) {
    if (password.size() < 6 || password.size() > 128) {
        throw ValidationError("Пароль должен содержать от 6 до 128 символов");
    }
    if (!isValidUtf8(password) || hasControlCharacters(password)) {
        throw ValidationError("Пароль содержит недопустимые символы");
    }
}

#pragma pack(push, 1)
struct CredentialsData {
    uint8_t salt[16];
    uint8_t hash[32];
};
#pragma pack(pop)
static_assert(sizeof(CredentialsData) == 48, "CredentialsData must be 48 bytes");

bool credentialsFileExists() {
    return fileExistsAndRegular(CREDENTIALS_FILE);
}

void registerCredentials(std::string& password) {
    validatePasswordPolicy(password);
    auto salt = generateSalt();
    auto hash = computeSaltedPasswordHash(salt, password);
    secureClearString(password);

    CredentialsData data{};
    std::memcpy(data.salt, salt.data(), 16);
    std::memcpy(data.hash, hash.data(), 32);

    // атомарная запись через temp
    {
        std::ofstream out(TEMP_FILE, std::ios::binary | std::ios::trunc);
        if (!out) throw FileIoError("Не удалось создать временный файл учётных данных");
        out.write(reinterpret_cast<const char*>(&data), sizeof(data));
        if (!out) throw FileIoError("Ошибка записи учётных данных");
    }
    replaceFileAtomically(TEMP_FILE, CREDENTIALS_FILE);
    secureZeroMemory(&data, sizeof(data));
}

bool verifyCredentials(std::string& password) {
    if (!credentialsFileExists()) {
        throw AuthError("Файл учётных данных отсутствует");
    }
    auto fileSize = std::filesystem::file_size(CREDENTIALS_FILE);
    if (fileSize != sizeof(CredentialsData)) {
        throw AuthError("Файл учётных данных повреждён");
    }

    CredentialsData data{};
    {
        std::ifstream in(CREDENTIALS_FILE, std::ios::binary);
        if (!in) throw FileIoError("Не удалось прочитать файл учётных данных");
        in.read(reinterpret_cast<char*>(&data), sizeof(data));
        if (!in) throw FormatError("Ошибка чтения файла учётных данных");
    }

    std::array<uint8_t, 16> salt{};
    std::memcpy(salt.data(), data.salt, 16);
    auto computed = computeSaltedPasswordHash(salt, password);
    secureClearString(password);

    std::array<uint8_t, 32> stored{};
    std::memcpy(stored.data(), data.hash, 32);
    secureZeroMemory(&data, sizeof(data));

    return constantTimeEquals(computed, stored);
}
