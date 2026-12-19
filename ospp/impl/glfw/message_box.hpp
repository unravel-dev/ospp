#pragma once

#include "../../message_box.h"

namespace os
{
namespace message_box
{
namespace detail
{
namespace glfw
{
/// GLFW has no message boxes.
inline auto show(kind /*type*/, const std::string& /*title*/, const std::string& /*message*/) noexcept -> bool
{
	return false;
}

inline auto ask(kind /*type*/,
				const std::string& /*title*/,
				const std::string& /*message*/,
				const std::vector<button>& /*buttons*/) noexcept -> int
{
	return -1;
}
} // namespace glfw
} // namespace detail
} // namespace message_box
} // namespace os
