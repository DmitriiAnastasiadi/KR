#include "deferred_delete/util/Uuid.hpp"

#include <array>
#include <iomanip>
#include <random>
#include <sstream>

namespace deferred_delete {

std::string GenerateUuidV4() {
    std::array<unsigned char, 16> bytes{};
    std::random_device randomDevice;
    std::mt19937_64 generator(randomDevice());
    std::uniform_int_distribution<int> distribution(0, 255);

    for (auto& byte : bytes) {
        byte = static_cast<unsigned char>(distribution(generator));
    }

    bytes[6] = static_cast<unsigned char>((bytes[6] & 0x0F) | 0x40);
    bytes[8] = static_cast<unsigned char>((bytes[8] & 0x3F) | 0x80);

    std::ostringstream stream;
    stream << std::hex << std::setfill('0');
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        stream << std::setw(2) << static_cast<int>(bytes[i]);
        if (i == 3 || i == 5 || i == 7 || i == 9) {
            stream << '-';
        }
    }

    return stream.str();
}

} // namespace deferred_delete
