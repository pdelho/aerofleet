#include "aerofleet/io/csv_reader.h"

#include <utility>

#include <spdlog/fmt/fmt.h>

#include "aerofleet/core/errors.h"
#include "aerofleet/utils/file_utils.h"
#include "aerofleet/utils/string_utils.h"

namespace aerofleet {

namespace {

std::vector<std::string> parseLine(std::string_view line, char delimiter, std::size_t lineNumber) {
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {  // "" -> literal quote
                    current.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current.push_back(c);
            }
        } else if (c == '"') {
            inQuotes = true;
        } else if (c == delimiter) {
            fields.emplace_back(utils::trim(current));
            current.clear();
        } else {
            current.push_back(c);
        }
    }
    if (inQuotes) {
        throw DataError(fmt::format("CSV line {}: unterminated quoted field", lineNumber));
    }
    fields.emplace_back(utils::trim(current));
    return fields;
}

}  // namespace

CsvTable::CsvTable(std::vector<std::string> header, std::vector<std::vector<std::string>> rows)
    : header_{std::move(header)}, rows_{std::move(rows)} {}

std::optional<std::size_t> CsvTable::columnIndex(std::string_view column) const {
    for (std::size_t i = 0; i < header_.size(); ++i) {
        if (header_[i] == column) {
            return i;
        }
    }
    return std::nullopt;
}

std::string_view CsvTable::cell(std::size_t row, std::string_view column) const {
    const auto index = columnIndex(column);
    if (!index) {
        throw DataError(fmt::format("CSV: missing required column '{}'", column));
    }
    return rows_.at(row).at(*index);  // .at() = bounds-checked access
}

std::optional<std::string_view> CsvTable::optionalCell(std::size_t row,
                                                       std::string_view column) const {
    const auto index = columnIndex(column);
    if (!index) {
        return std::nullopt;
    }
    const std::string& value = rows_.at(row).at(*index);
    if (value.empty()) {
        return std::nullopt;
    }
    return std::string_view{value};
}

CsvTable parseCsv(std::string_view content, char delimiter) {
    std::vector<std::string> header;
    std::vector<std::vector<std::string>> rows;

    std::size_t lineNumber = 0;
    for (const std::string_view rawLine : utils::split(content, '\n')) {
        ++lineNumber;
        const std::string_view line = utils::trim(rawLine);
        if (line.empty() || line.front() == '#') {
            continue;
        }
        auto fields = parseLine(line, delimiter, lineNumber);
        if (header.empty()) {
            header = std::move(fields);
            continue;
        }
        if (fields.size() != header.size()) {
            throw DataError(fmt::format("CSV line {}: expected {} columns but found {}", lineNumber,
                                        header.size(), fields.size()));
        }
        rows.push_back(std::move(fields));
    }
    return CsvTable{std::move(header), std::move(rows)};
}

CsvTable readCsv(const std::filesystem::path& path, char delimiter) {
    const auto content = utils::readFile(path);
    if (!content) {
        throw DataError(fmt::format("Cannot read CSV file '{}'", path.string()));
    }
    try {
        return parseCsv(*content, delimiter);
    } catch (const DataError& error) {
        // Re-throw adding the file name: exceptions can be enriched while they travel up.
        throw DataError(fmt::format("{}: {}", path.string(), error.what()));
    }
}

}  // namespace aerofleet
