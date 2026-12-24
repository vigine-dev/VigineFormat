#include "labeltext.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace vigine::format
{
namespace
{
constexpr std::string_view kCutMark       = "..";
constexpr std::size_t kMostBytesOfALetter = 4;

bool continuesALetter(char byte) { return (static_cast<unsigned char>(byte) & 0xC0U) == 0x80U; }
} // namespace

std::string cutLabel(std::string text, std::size_t longest)
{
    if (text.size() <= longest)
        return text;
    const std::size_t room = longest - kCutMark.size();
    std::size_t end        = room;
    // Back to the first byte of the letter the cut falls into; bytes that are no UTF-8 stay as they
    // are.
    while (end > 0 && room - end < kMostBytesOfALetter && continuesALetter(text[end]))
        --end;
    if (continuesALetter(text[end]))
        end = room;
    text.resize(end);
    return text += kCutMark;
}
} // namespace vigine::format
