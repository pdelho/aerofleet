#include "aerofleet/utils/file_utils.h"

#include <fstream>
#include <sstream>

namespace aerofleet::utils {

std::optional<std::string> readFile(const std::filesystem::path& path) {
    std::ifstream in{path, std::ios::in | std::ios::binary};
    if (!in) {
        return std::nullopt;
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

}  // namespace aerofleet::utils
