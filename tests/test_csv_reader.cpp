#include <gtest/gtest.h>

#include "aerofleet/core/errors.h"
#include "aerofleet/io/csv_reader.h"
#include "test_helpers.h"

using namespace aerofleet;

TEST(CsvReader, ParsesHeaderAndRows) {
    const CsvTable table = parseCsv("id,name\nA,Alpha\nB,Bravo\n");
    ASSERT_EQ(table.rowCount(), 2U);
    EXPECT_EQ(table.header(), (std::vector<std::string>{"id", "name"}));
    EXPECT_EQ(table.cell(0, "id"), "A");
    EXPECT_EQ(table.cell(1, "name"), "Bravo");
    EXPECT_EQ(table.columnIndex("name"), 1U);
    EXPECT_FALSE(table.columnIndex("nope").has_value());
}

TEST(CsvReader, SkipsCommentsBlankLinesAndHandlesCrlf) {
    const CsvTable table = parseCsv("# comment\r\n\r\nid,name\r\nA,Alpha\r\n");
    ASSERT_EQ(table.rowCount(), 1U);
    EXPECT_EQ(table.cell(0, "name"), "Alpha");  // no stray '\r'
}

TEST(CsvReader, SupportsQuotedFieldsAndEscapedQuotes) {
    const CsvTable table = parseCsv("id,name\nA,\"Doe, John\"\nB,\"say \"\"hi\"\"\"\n");
    EXPECT_EQ(table.cell(0, "name"), "Doe, John");
    EXPECT_EQ(table.cell(1, "name"), "say \"hi\"");
}

TEST(CsvReader, OptionalCellIsNulloptForEmptyOrMissingColumns) {
    const CsvTable table = parseCsv("id,callsign\nA,\nB,X\n");
    EXPECT_FALSE(table.optionalCell(0, "callsign").has_value());  // empty
    EXPECT_EQ(table.optionalCell(1, "callsign"), "X");
    EXPECT_FALSE(table.optionalCell(0, "no_such_column").has_value());
}

TEST(CsvReader, MandatoryCellOnMissingColumnThrows) {
    const CsvTable table = parseCsv("id\nA\n");
    EXPECT_THROW((void)table.cell(0, "name"), DataError);
}

TEST(CsvReader, MalformedInputThrowsDataError) {
    EXPECT_THROW((void)parseCsv("a,b\n1,2,3\n"), DataError);   // too many columns
    EXPECT_THROW((void)parseCsv("a,b\n1\n"), DataError);       // too few columns
    EXPECT_THROW((void)parseCsv("a,b\n1,\"oops\n"), DataError);  // unterminated quote
}

TEST(CsvReader, MissingFileThrowsDataError) {
    EXPECT_THROW((void)readCsv("/definitely/not/here.csv"), DataError);
}

TEST(CsvReader, ReadsAFixtureFile) {
    const CsvTable table = readCsv(testing_helpers::fixture("planes_test.csv"));
    EXPECT_EQ(table.rowCount(), 3U);
    EXPECT_EQ(table.cell(2, "name"), "Test, Grounded");
}
