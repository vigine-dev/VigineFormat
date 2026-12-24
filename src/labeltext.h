#pragma once

#include <cstddef>
#include <string>

namespace vigine::format
{
// `text` as a label of at most `longest` bytes: a longer one is cut between two letters and ends
// with "..".
[[nodiscard]] std::string cutLabel(std::string text, std::size_t longest);
} // namespace vigine::format
