#pragma once

#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

namespace formattest
{

// Assembles a minimal one-page uncompressed PDF with a correct xref table --
// offsets are computed, not hand-counted, so the file stays valid.
inline std::string buildTinyPdf(const std::string &text)
{
    const std::string content        = "BT /F1 12 Tf 72 712 Td (" + text + ") Tj ET\n";
    std::vector<std::string> objects = {
        "1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n",
        "2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n",
        std::string{"3 0 obj\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] "} +
            "/Contents 4 0 R /Resources << /Font << /F1 5 0 R >> >> >>\nendobj\n",
        "4 0 obj\n<< /Length " + std::to_string(content.size()) + " >>\nstream\n" + content +
            "endstream\nendobj\n",
        "5 0 obj\n<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>\nendobj\n",
    };

    std::string pdf = "%PDF-1.4\n";
    std::vector<std::size_t> offsets;
    for (const auto &object : objects)
    {
        offsets.push_back(pdf.size());
        pdf += object;
    }
    const std::size_t xrefStart  = pdf.size();
    pdf                         += "xref\n0 " + std::to_string(objects.size() + 1) + "\n";
    pdf                         += "0000000000 65535 f \n";
    for (const std::size_t offset : offsets)
    {
        char line[32];
        (void)std::snprintf(line, sizeof(line), "%010zu 00000 n \n", offset);
        pdf += line;
    }
    pdf += "trailer\n<< /Size " + std::to_string(objects.size() + 1) +
           " /Root 1 0 R >>\nstartxref\n" + std::to_string(xrefStart) + "\n%%EOF\n";
    return pdf;
}

} // namespace formattest
