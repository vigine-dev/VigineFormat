#include "vigine/format/identify.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <string_view>

namespace vigine::format
{
namespace
{
// Compares without allocating: the identifiers are noexcept, and a lowered copy of the content
// could throw.
bool sameLetter(char letter, char lowered)
{
    return std::tolower(static_cast<unsigned char>(letter)) == static_cast<unsigned char>(lowered);
}

bool containsIgnoringCase(std::string_view haystack, std::string_view loweredNeedle)
{
    return std::search(haystack.begin(), haystack.end(), loweredNeedle.begin(), loweredNeedle.end(),
                       sameLetter) != haystack.end();
}

// The text from `at` on, without the out_of_range a substr may throw: the identifiers are noexcept.
std::string_view from(std::string_view text, std::size_t at) noexcept
{
    return at <= text.size() ? std::string_view{text.data() + at, text.size() - at}
                             : std::string_view{};
}

bool equalsIgnoringCase(std::string_view text, std::string_view lowered)
{
    return text.size() == lowered.size() &&
           std::equal(text.begin(), text.end(), lowered.begin(), sameLetter);
}

bool contains(std::string_view haystack, std::string_view needle)
{
    return haystack.find(needle) != std::string_view::npos;
}
} // namespace

std::string_view formatName(KnownFormat format) noexcept
{
    switch (format)
    {
    case KnownFormat::Dot:
        return "dot";
    case KnownFormat::Mermaid:
        return "mermaid";
    case KnownFormat::GraphMl:
        return "graphml";
    case KnownFormat::PlantUml:
        return "plantuml";
    case KnownFormat::Json:
        return "json";
    case KnownFormat::EdgeList:
        return "edgelist";
    case KnownFormat::GraphQl:
        return "graphql";
    case KnownFormat::Protobuf:
        return "protobuf";
    case KnownFormat::Sql:
        return "sql";
    case KnownFormat::FlameGraph:
        return "flamegraph";
    case KnownFormat::Yaml:
        return "yaml";
    case KnownFormat::Toml:
        return "toml";
    case KnownFormat::Xml:
        return "xml";
    case KnownFormat::Pdf:
        return "pdf";
    case KnownFormat::OpenApi:
        return "openapi";
    case KnownFormat::Obj:
        return "obj";
    case KnownFormat::Stl:
        return "stl";
    case KnownFormat::Ply:
        return "ply";
    case KnownFormat::Xyz:
        return "xyz";
    case KnownFormat::Vox:
        return "vox";
    case KnownFormat::Unknown:
    default:
        return "unknown";
    }
}

namespace
{
KnownFormat identifyBinaryMagic(std::string_view content) noexcept
{
    if (content.rfind("%PDF-", 0) == 0)
        return KnownFormat::Pdf;
    if (content.rfind("VOX ", 0) == 0)
        return KnownFormat::Vox;
    if (content.rfind("ply", 0) == 0 && content.find("end_header") != std::string_view::npos)
        return KnownFormat::Ply;
    if (content.rfind("solid", 0) == 0 && contains(content, "facet"))
        return KnownFormat::Stl;
    return KnownFormat::Unknown;
}

KnownFormat identifyDeclarativeText(std::string_view content, std::size_t firstGlyph) noexcept
{
    if (containsIgnoringCase(content, "create table"))
        return KnownFormat::Sql;
    if (contains(content, "syntax =") || (contains(content, "message ") && contains(content, "{")))
        return KnownFormat::Protobuf;
    if (contains(content, "scalar ") || contains(content, "type Query") ||
        contains(content, "schema {"))
        return KnownFormat::GraphQl;
    // Mermaid before DOT: a Mermaid "A-->B" arrow contains the DOT "->", and
    // both languages open with the word "graph" -- Mermaid follows it with a
    // direction token, DOT with a brace or a name.
    const auto mermaidHeader = [&]() {
        if (from(content, firstGlyph).starts_with("flowchart"))
            return true;
        if (!from(content, firstGlyph).starts_with("graph "))
            return false;
        const std::string_view direction = from(content, firstGlyph + 6);
        return direction.starts_with("TD") || direction.starts_with("TB") ||
               direction.starts_with("LR") || direction.starts_with("RL") ||
               direction.starts_with("BT");
    };
    if (mermaidHeader() || contains(content, "-->") || contains(content, "-.->") ||
        contains(content, "==>"))
        return KnownFormat::Mermaid;
    if (contains(content, "digraph") || contains(content, "->") ||
        from(content, firstGlyph).starts_with("graph "))
        return KnownFormat::Dot;

    return KnownFormat::Unknown;
}
} // namespace

KnownFormat identifyContent(std::string_view content) noexcept
{
    if (content.empty())
        return KnownFormat::Unknown;

    // Binary magic first -- it cannot be confused with any text probe.
    if (const KnownFormat binary = identifyBinaryMagic(content); binary != KnownFormat::Unknown)
        return binary;

    const std::size_t firstGlyph = content.find_first_not_of(" \t\r\n");
    if (firstGlyph == std::string_view::npos)
        return KnownFormat::Unknown;
    const char lead = content[firstGlyph];

    // A schema-on-top wins over its carrier: an OpenAPI spec IS json or yaml,
    // but the more specific verdict is the useful one.
    if (contains(content, "\"openapi\"") || contains(content, "openapi:") ||
        contains(content, "\"swagger\"") || contains(content, "swagger:"))
        return KnownFormat::OpenApi;

    if (lead == '{' || lead == '[')
        return KnownFormat::Json;
    if (contains(content, "@startuml") || contains(content, "<|--"))
        return KnownFormat::PlantUml;
    if (contains(content, "<graphml"))
        return KnownFormat::GraphMl;
    if (lead == '<')
        return KnownFormat::Xml;
    if (from(content, firstGlyph).starts_with("---"))
        return KnownFormat::Yaml;

    return identifyDeclarativeText(content, firstGlyph);
}

KnownFormat identifyExtension(std::string_view fileName) noexcept
{
    const std::size_t dot = fileName.find_last_of('.');
    if (dot == std::string_view::npos || dot + 1 >= fileName.size())
        return KnownFormat::Unknown;
    const std::string_view ext = from(fileName, dot + 1);

    struct Mapping
    {
        std::string_view extension;
        KnownFormat format;
    };
    static constexpr std::array<Mapping, 28> kMappings = {
        {
         {"dot", KnownFormat::Dot},
         {"gv", KnownFormat::Dot},
         {"mmd", KnownFormat::Mermaid},
         {"mermaid", KnownFormat::Mermaid},
         {"graphml", KnownFormat::GraphMl},
         {"puml", KnownFormat::PlantUml},
         {"plantuml", KnownFormat::PlantUml},
         {"wsd", KnownFormat::PlantUml},
         {"json", KnownFormat::Json},
         {"ipynb", KnownFormat::Json},
         {"gql", KnownFormat::GraphQl},
         {"graphql", KnownFormat::GraphQl},
         {"proto", KnownFormat::Protobuf},
         {"sql", KnownFormat::Sql},
         {"ddl", KnownFormat::Sql},
         {"folded", KnownFormat::FlameGraph},
         {"collapsed", KnownFormat::FlameGraph},
         {"yaml", KnownFormat::Yaml},
         {"yml", KnownFormat::Yaml},
         {"toml", KnownFormat::Toml},
         {"xml", KnownFormat::Xml},
         {"pdf", KnownFormat::Pdf},
         {"obj", KnownFormat::Obj},
         {"stl", KnownFormat::Stl},
         {"ply", KnownFormat::Ply},
         {"xyz", KnownFormat::Xyz},
         {"pts", KnownFormat::Xyz},
         {"vox", KnownFormat::Vox},
         }
    };
    for (const auto &mapping : kMappings)
        if (equalsIgnoringCase(ext, mapping.extension))
            return mapping.format;
    return KnownFormat::Unknown;
}

KnownFormat identify(std::string_view fileName, std::string_view content) noexcept
{
    const KnownFormat byContent = identifyContent(content);
    if (byContent != KnownFormat::Unknown)
        return byContent;
    return identifyExtension(fileName);
}

} // namespace vigine::format
