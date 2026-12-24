#include "tinypdf.h"
#include "vigine/format/diagrammodel.h"
#include "vigine/format/documentimporters.h"
#include <vigine/unittest/unittest.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <vector>

namespace
{
using namespace vigine::format;
using formattest::buildTinyPdf;

VIGINE_TEST(PdfImporter, TinyDocumentBecomesPagesAndTextRuns)
{
    const std::string path = (std::filesystem::temp_directory_path() / "vigineformat_tiny.pdf").string();
    {
        std::ofstream out(path, std::ios::binary);
        out << buildTinyPdf("Hello CodeMap");
    }

    const auto pdf = createPdfImporter();
    const auto model = pdf->importFile(path);
    VIGINE_ASSERT_TRUE(model.has_value());
    const auto hasLabel = [&](const std::string &label) {
        return std::any_of(model->nodes().begin(), model->nodes().end(),
                           [&](const DiagramNode &node) { return node.label() == label; });
    };
    VIGINE_EXPECT_TRUE(hasLabel("Page 1"));
    VIGINE_EXPECT_TRUE(hasLabel("Hello CodeMap"));
    (void)std::remove(path.c_str());
}

// The path is text a caller of either system gives: on Windows its folder ends with a backslash,
// elsewhere the same text is one file name.
// @Req:REQ_FORMAT_document_002
VIGINE_TEST(PdfImporter, AFileUnderABackslashIsCalledByItsNameAlone)
{
    const auto folder      = std::filesystem::temp_directory_path() / "vigineformat_named";
    const std::string path = (folder / "papers\\plain.pdf").string();
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    {
        std::ofstream out(path, std::ios::binary);
        out << buildTinyPdf("one");
    }

    const auto model = createPdfImporter()->importFile(path);
    std::filesystem::remove_all(folder);
    VIGINE_ASSERT_TRUE(model.has_value());
    VIGINE_ASSERT_FALSE(model->nodes().empty());
    VIGINE_EXPECT_EQ(model->nodes().front().label(), "plain.pdf");
}

VIGINE_TEST(PdfImporter, MissingOrBrokenFileYieldsNoModel)
{
    const auto pdf = createPdfImporter();
    VIGINE_EXPECT_FALSE(pdf->importFile("/nonexistent/definitely_missing.pdf").has_value());
    const std::string path = (std::filesystem::temp_directory_path() / "vigineformat_broken.pdf").string();
    {
        std::ofstream out(path, std::ios::binary);
        out << "%PDF-1.4\nthis is not really a pdf";
    }
    VIGINE_EXPECT_FALSE(pdf->importFile(path).has_value());
    (void)std::remove(path.c_str());
}
} // namespace
