#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace aerofleet {

/// In-memory CSV table: one header row + data rows, cells addressed by column NAME.
///
/// Lifetime warning: cell()/optionalCell() return std::string_view INTO this table.
/// Never keep the view after the table is destroyed (a classic dangling-view bug):
///     auto bad = readCsv(path).cell(0, "id");   // table is a temporary -> `bad` dangles!
class CsvTable {
public:
    CsvTable(std::vector<std::string> header, std::vector<std::vector<std::string>> rows);

    [[nodiscard]] const std::vector<std::string>& header() const noexcept { return header_; }
    [[nodiscard]] std::size_t rowCount() const noexcept { return rows_.size(); }

    [[nodiscard]] std::optional<std::size_t> columnIndex(std::string_view column) const;

    /// Mandatory cell. Throws DataError if the column does not exist.
    [[nodiscard]] std::string_view cell(std::size_t row, std::string_view column) const;

    /// Optional cell: `nullopt` when the column is missing OR the cell is empty.
    [[nodiscard]] std::optional<std::string_view> optionalCell(std::size_t row,
                                                               std::string_view column) const;

private:
    std::vector<std::string> header_;
    std::vector<std::vector<std::string>> rows_;
};

/// Parses CSV text. Supports "quoted, fields" and "" escaped quotes. Blank lines and lines
/// starting with '#' are skipped. Throws DataError on ragged rows or unterminated quotes.
[[nodiscard]] CsvTable parseCsv(std::string_view content, char delimiter = ',');

/// Reads and parses a CSV file. Throws DataError if it cannot be read.
[[nodiscard]] CsvTable readCsv(const std::filesystem::path& path, char delimiter = ',');

}  // namespace aerofleet
