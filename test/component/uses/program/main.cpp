// The format library as the engine uses it (its kernel JSON: the codec and the value factory it
// publishes, the JSON access over them; the module API's description in TOML and its parameters in
// JSON): one command per use, each printing one JSON line the component scenarios of
// test/component/uses read.
#include "vigine/format/datavalue.h"
#include "vigine/format/diagrammodel.h"
#include "vigine/format/documentimporters.h"
#include "vigine/format/idatavalue.h"
#include "vigine/format/idatavaluefactory.h"
#include "vigine/format/jsoncodec.h"
#include "vigine/format/pointcloud.h"
#include "vigine/format/tomlcodec.h"

#include "../../../tinypdf.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <ios>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace
{
using namespace vigine::format;

const char *said(bool value) { return value ? "true" : "false"; }

std::unique_ptr<IDataValue> sample(const IDataValueFactory &values)
{
    std::unique_ptr<IDataValue> root = values.table();
    root->set("name", values.string("map"));
    root->set("count", values.integer(3));
    root->set("ratio", values.floating(0.5));
    root->set("on", values.boolean(true));
    root->set("none", values.null());
    std::unique_ptr<IDataValue> list = values.array();
    list->append(values.integer(1));
    list->append(values.string("two"));
    root->set("list", std::move(list));
    return root;
}

int writes()
{
    const std::unique_ptr<IJsonCodec> codec         = createJsonCodec();
    const std::unique_ptr<IDataValueFactory> values = createDataValueFactory();
    const std::unique_ptr<IDataValue> root          = sample(*values);
    const std::string indented = codec->serialize(*root, JsonWriteOptions{2, true, false});
    const std::string compact  = codec->serialize(*root, JsonWriteOptions{-1, true, true});
    const bool sorted          = indented.find("\"count\"") < indented.find("\"list\"") &&
                                 indented.find("\"list\"") < indented.find("\"name\"") &&
                                 indented.find("\"name\"") < indented.find("\"none\"");
    const bool back =
        codec->parseValue(indented)->equals(*root) && codec->parseValue(compact)->equals(*root);
    std::printf("{\"round_trip\":%s,\"sorted\":%s,\"indented\":%s,\"compact_one_line\":%s}\n",
                said(back), said(sorted), said(indented.find("\n  \"") != std::string::npos),
                said(compact.find('\n') == std::string::npos));
    return 0;
}

int replaces()
{
    const std::unique_ptr<IJsonCodec> codec         = createJsonCodec();
    const std::unique_ptr<IDataValueFactory> values = createDataValueFactory();
    std::unique_ptr<IDataValue> root                = values->table();
    root->set("text", values->string(std::string_view{"a\xff"
                                                      "b"}));
    const std::string written = codec->serialize(*root, JsonWriteOptions{-1, true, true});
    std::printf("{\"replaced\":%s}\n", said(written.find("a\xEF\xBF\xBD"
                                                         "b") != std::string::npos));
    return 0;
}

int reads()
{
    const std::unique_ptr<IJsonCodec> codec = createJsonCodec();
    std::unique_ptr<IDataValue> root =
        codec->parseValue(R"({"task":"7","steps":[1,2,3],"done":false,"rate":1.5})");
    const IDataValue &read = *root;
    const bool kinds =
        read.kind() == DataKind::Table && read.at("task").kind() == DataKind::String &&
        read.at("steps").kind() == DataKind::Array && read.at("done").kind() == DataKind::Boolean;
    const bool values  = read.at("task").asString() == "7" && read.at("steps").size() == 3 &&
                         read.at("steps").elementAt(2).asInteger() == 3 &&
                         !read.at("done").asBoolean() && read.at("rate").asFloating() == 1.5;
    const bool missing = read.find("absent") == nullptr;
    std::unique_ptr<IDataValue> copy = root->clone();
    const bool cloned                = copy->equals(*root);
    copy->set("task", createDataValueFactory()->string("8"));
    const bool setReplaces = copy->at("task").asString() == "8" &&
                             root->at("task").asString() == "7" && !copy->equals(*root);
    std::printf("{\"kinds\":%s,\"values\":%s,\"missing_is_none\":%s,\"keys\":%zu,\"cloned\":%s,"
                "\"set_replaces\":%s}\n",
                said(kinds), said(values), said(missing), read.size(), said(cloned),
                said(setReplaces));
    return 0;
}

int parameters()
{
    const std::unique_ptr<IJsonCodec> codec = createJsonCodec();
    const DataValue given                   = codec->parse(R"({"task":"7","standing":null})");
    bool refused = false, placed = false;
    try
    {
        (void)codec->parse("{\"task\": }");
    } catch (const JsonParseError &error)
    {
        refused = true;
        placed  = error.line() == 1 && error.column() > 0;
    }
    std::printf(
        "{\"table\":%s,\"null_kept\":%s,\"keys\":%zu,\"broken_refused\":%s,\"broken_placed\":%s}\n",
        said(given.kind() == DataKind::Table), said(given.at("standing").kind() == DataKind::Null),
        given.keys().size(), said(refused), said(placed));
    return 0;
}

int describes()
{
    const std::unique_ptr<ITomlCodec> codec = createTomlCodec();
    const DataValue document = codec->parse("module = \"store\"\n\n[[service]]\nname = "
                                            "\"files\"\n\n[[service.method]]\nname = \"read\"\n");
    const DataValue *named   = document.find("module");
    const DataValue *list    = document.find("service");
    const bool module =
        named != nullptr && named->kind() == DataKind::String && named->asString() == "store";
    const bool services =
        list != nullptr && list->kind() == DataKind::Array && list->size() == 1 &&
        list->elementAt(0).at("name").asString() == "files" &&
        list->elementAt(0).at("method").elementAt(0).at("name").asString() == "read";
    bool refused = false;
    try
    {
        (void)codec->parse("module = \n");
    } catch (const TomlParseError &)
    {
        refused = true;
    }
    std::printf("{\"keys\":%zu,\"module\":%s,\"services\":%s,\"broken_refused\":%s}\n",
                document.keys().size(), said(module), said(services), said(refused));
    return 0;
}

// A module beside the program, opened as the engine's kernel opens one: its names stay its own.
int moduleCatches(const std::filesystem::path &program)
{
#if defined(_WIN32)
    const std::filesystem::path file = program.parent_path() / "vigineformat_usesmodule.dll";
    HMODULE module                   = LoadLibraryW(file.c_str());
    const auto asked = module == nullptr
                           ? nullptr
                           : reinterpret_cast<int (*)()>(GetProcAddress(module, "notCaughtByType"));
#else
    const std::filesystem::path file = program.parent_path() / "vigineformat_usesmodule.so";
    void *module                     = dlopen(file.c_str(), RTLD_NOW | RTLD_LOCAL);
    const auto asked =
        module == nullptr ? nullptr : reinterpret_cast<int (*)()>(dlsym(module, "notCaughtByType"));
#endif
    const int missed = asked == nullptr ? -1 : asked();
    std::printf("{\"opened\":%s,\"caught_by_type\":%s,\"missed\":%d}\n", said(asked != nullptr),
                said(missed == 0), missed);
    return 0;
}

// A PDF document of one page, read back; and a file that only begins as one.
int readsPdf()
{
    const std::filesystem::path file =
        std::filesystem::temp_directory_path() / "vigineformat_uses_tiny.pdf";
    std::ofstream{file, std::ios::binary} << formattest::buildTinyPdf("Hello CodeMap");
    const auto pdf      = createPdfImporter();
    const auto model    = pdf->importFile(file.string());
    const auto hasLabel = [&model](std::string_view label) {
        return model.has_value() &&
               std::any_of(model->nodes().begin(), model->nodes().end(),
                           [label](const DiagramNode &node) { return node.label() == label; });
    };
    const bool pages = hasLabel("Page 1");
    const bool runs  = hasLabel("Hello CodeMap");
    std::ofstream{file, std::ios::binary} << "%PDF-1.4\nthis is not really a pdf";
    const bool refused = !pdf->importFile(file.string()).has_value();
    std::filesystem::remove(file);
    std::printf("{\"pages_as_expected\":%s,\"runs_as_expected\":%s,\"broken_refused\":%s}\n",
                said(pages), said(runs), said(refused));
    return 0;
}

#if defined(_MSC_VER) && !defined(__clang__)
#define VIGINEFORMAT_USES_OWN_FRAME __declspec(noinline)
#else
#define VIGINEFORMAT_USES_OWN_FRAME __attribute__((noinline))
#endif

// The error of a broken text that was made in this frame, and is read when the frame is gone.
template <typename Codec>
VIGINEFORMAT_USES_OWN_FRAME std::exception_ptr errorOf(const Codec &codec, std::string_view broken)
{
    const std::string text{broken};
    try
    {
        (void)codec.parse(text);
    } catch (...)
    {
        return std::current_exception();
    }
    return nullptr;
}

template <typename Error>
std::pair<bool, bool> placeAndReason(const std::exception_ptr &kept)
{
    try
    {
        if (kept)
            std::rethrow_exception(kept);
    } catch (const Error &error)
    {
        return {error.line() == 2 && error.column() > 0, !std::string{error.what()}.empty()};
    }
    return {false, false};
}

int keepsErrors()
{
    const std::exception_ptr json      = errorOf(*createJsonCodec(), "{\n\"task\": }");
    const std::exception_ptr toml      = errorOf(*createTomlCodec(), "name = \"a\"\nmodule = \n");
    const auto [jsonPlace, jsonReason] = placeAndReason<JsonParseError>(json);
    const auto [tomlPlace, tomlReason] = placeAndReason<TomlParseError>(toml);
    std::printf("{\"json_place\":%s,\"json_reason\":%s,\"toml_place\":%s,\"toml_reason\":%s}\n",
                said(jsonPlace), said(jsonReason), said(tomlPlace), said(tomlReason));
    return 0;
}

std::size_t edgesOf(const IPointCloudImporter &reader, std::string_view file)
{
    const std::optional<PointCloud> form = reader.import(file);
    return form ? form->edges().size() : 0;
}

// A pyramid over a triangle: four points, four faces and six edges, each edge of two faces.
int readsPyramid()
{
    constexpr std::string_view kPoints = "0 0 0\n1 0 0\n0 1 0\n0 0 1\n";
    std::string obj;
    for (std::size_t at = 0; at < kPoints.size(); at += 6)
        obj += "v " + std::string{kPoints.substr(at, 6)};
    obj += "f 1 2 3\nf 1 2 4\nf 2 3 4\nf 3 1 4\n";
    const std::string ply =
        "ply\nformat ascii 1.0\nelement vertex 4\nproperty float x\nproperty float y\n"
        "property float z\nelement face 4\nproperty list uchar int vertex_indices\n"
        "end_header\n" +
        std::string{kPoints} + "3 0 1 2\n3 0 1 3\n3 1 2 3\n3 2 0 3\n";
    std::printf("{\"obj_edges\":%zu,\"ply_edges\":%zu}\n", edgesOf(*createObjImporter(), obj),
                edgesOf(*createPlyImporter(), ply));
    return 0;
}

int run(int argc, char **argv)
{
    const std::map<std::string, std::function<int()>> commands{
        {"write",       writes                                   },
        {"replace",     replaces                                 },
        {"read",        reads                                    },
        {"parameters",  parameters                               },
        {"describe",    describes                                },
        {"pdf-tiny",    readsPdf                                 },
        {"broken-kept", keepsErrors                              },
        {"pyramid",     readsPyramid                             },
        {"module",      [argv] { return moduleCatches(argv[0]); }}
    };
    const auto found = argc == 2 ? commands.find(argv[1]) : commands.end();
    if (found == commands.end())
    {
        std::printf("{\"refused\":\"one command of: write replace read parameters describe "
                    "pdf-tiny broken-kept pyramid module\"}\n");
        return 2;
    }
    return found->second();
}
} // namespace

int main(int argc, char **argv)
{
    try
    {
        return run(argc, argv);
    } catch (const std::exception &error)
    {
        std::printf("{\"refused\":\"the command threw: %s\"}\n", error.what());
        return 3;
    } catch (...)
    {
        std::printf("{\"refused\":\"the command threw\"}\n");
        return 3;
    }
}
