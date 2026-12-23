// Reads one file by the public interface of the library and writes what it got as lines of text,
// for the scenarios of test/component/formats.
#include "vigine/format/diagramimporters.h"
#include "vigine/format/diagrammodel.h"
#include "vigine/format/documentimporters.h"
#include "vigine/format/identify.h"
#include "vigine/format/pointcloud.h"
#include "vigine/format/tomlcodec.h"

#include <cstddef>
#include <exception>
#include <fstream>
#include <functional>
#include <ios>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace
{
using namespace vigine::format;

std::string contentOf(const std::string &path)
{
    std::ifstream file{path, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
}

int writeDiagram(const std::optional<DiagramModel> &model)
{
    if (!model)
    {
        std::cout << "not read\n";
        return 0;
    }
    for (const DiagramNode &node : model->nodes())
        std::cout << "node " << node.id() << (node.label().empty() ? "" : ": ") << node.label()
                  << '\n';
    for (const DiagramEdge &edge : model->edges())
        std::cout << "edge " << edge.from() << (edge.directed() ? " -> " : " -- ") << edge.to()
                  << (edge.label().empty() ? "" : ": ") << edge.label() << '\n';
    return 0;
}

int diagram(const std::string &format, const std::string &path)
{
    const std::map<std::string, std::function<std::unique_ptr<IDiagramImporter>()>> readers{
        {"dot",        createDotImporter       },
        {"mermaid",    createMermaidImporter   },
        {"graphml",    createGraphMlImporter   },
        {"edgelist",   createEdgeListImporter  },
        {"json",       createJsonTreeImporter  },
        {"plantuml",   createPlantUmlImporter  },
        {"flamegraph", createFlameGraphImporter},
        {"graphql",    createGraphQlImporter   },
        {"protobuf",   createProtobufImporter  },
        {"sql",        createSqlErdImporter    },
        {"yaml",       createYamlTreeImporter  },
        {"toml",       createTomlTreeImporter  },
        {"openapi",    createOpenApiImporter   }
    };
    return writeDiagram(readers.at(format)()->import(contentOf(path)));
}

int form(const std::string &format, const std::string &path)
{
    const std::map<std::string, std::function<std::unique_ptr<IPointCloudImporter>()>> readers{
        {"obj", createObjImporter},
        {"stl", createStlImporter},
        {"ply", createPlyImporter},
        {"xyz", createXyzImporter},
        {"vox", createVoxImporter}
    };
    const std::optional<PointCloud> read = readers.at(format)()->import(contentOf(path));
    if (!read)
    {
        std::cout << "not read\n";
        return 0;
    }
    for (const Vec3f &point : read->points())
        std::cout << "point " << point.x() << ' ' << point.y() << ' ' << point.z() << '\n';
    for (const auto &[from, to] : read->edges())
        std::cout << "edge " << from << ' ' << to << '\n';
    return 0;
}

int document(const std::string &runs, const std::string &path)
{
    return writeDiagram(createPdfImporter()->importFile(path, std::stoul(runs)));
}

int name(const std::string &by, const std::string &path)
{
    const std::string content = by == "name" ? std::string{} : contentOf(path);
    const KnownFormat found   = by == "content" ? identifyContent(content)
                                : by == "name"  ? identifyExtension(path)
                                                : identify(path, content);
    std::cout << formatName(found) << '\n';
    return 0;
}

int rewriteToml(const std::string &key, const std::string &path)
{
    const std::unique_ptr<ITomlCodec> codec = createTomlCodec();
    const DataValue read                    = codec->parse(contentOf(path));
    try
    {
        std::cout << codec->serialize(key == "whole" ? read : read.at(key)) << '\n';
    } catch (const std::invalid_argument &refused)
    {
        std::cout << "refused: " << refused.what() << '\n';
    }
    return 0;
}

int run(const std::vector<std::string> &words)
{
    const std::map<std::string, std::function<int(const std::string &, const std::string &)>>
        orders{
            {"diagram",  diagram    },
            {"form",     form       },
            {"document", document   },
            {"identify", name       },
            {"toml",     rewriteToml}
    };
    const auto order = words.size() == 4 ? orders.find(words[1]) : orders.end();
    if (order == orders.end())
    {
        std::cerr
            << "usage: vigineformat_formats diagram|form|document|identify|toml <how> <file>\n";
        return 2;
    }
    return order->second(words[2], words[3]);
}
} // namespace

int main(int argc, char **argv)
{
    try
    {
        return run({argv, argv + argc});
    } catch (const std::exception &error)
    {
        std::cerr << "ended by: " << error.what() << '\n';
        return 3;
    }
}
