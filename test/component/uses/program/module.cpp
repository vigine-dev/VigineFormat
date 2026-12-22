// A module of a program as the engine's kernel opens one: a library of its own whose names stay inside it. It says how many
// of the errors the library throws for a broken text it does not catch by their types (REQ_FORMAT_uses_006).
#include "vigine/format/datavalue.h"
#include "vigine/format/jsoncodec.h"
#include "vigine/format/tomlcodec.h"

#include <exception>

#if defined(_WIN32)
#define SHOWN __declspec(dllexport)
#else
#define SHOWN __attribute__((visibility("default")))
#endif

namespace
{

template <class Error, class Call> bool caughtByType(const Call &call)
{
    try
    {
        call();
    } catch (const Error &)
    {
        return true;
    } catch (const std::exception &)
    {
        return false;
    }
    return false;
}

} // namespace

extern "C" SHOWN int notCaughtByType()
{
    int missed = 0;
    if (!caughtByType<vigine::format::JsonParseError>(
            [] { (void)vigine::format::createJsonCodec()->parse("{\"a\":"); }))
        ++missed;
    if (!caughtByType<vigine::format::TomlParseError>(
            [] { (void)vigine::format::createTomlCodec()->parse("a = = 1"); }))
        ++missed;
    return missed;
}
