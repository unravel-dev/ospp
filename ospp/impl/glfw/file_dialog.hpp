#pragma once

#include "../../file_dialog.h"

namespace os
{
namespace file_dialog
{
namespace detail
{
namespace glfw
{
/// GLFW has no file dialogs.
inline auto get_unsupported_result() -> result
{
	return {outcome::failed, {}, "The GLFW backend has no file dialogs."};
}

inline auto open_file(const options& /*opts*/) -> result
{
	return get_unsupported_result();
}

inline auto save_file(const options& /*opts*/) -> result
{
	return get_unsupported_result();
}

inline auto pick_folder(const options& /*opts*/) -> result
{
	return get_unsupported_result();
}
} // namespace glfw
} // namespace detail
} // namespace file_dialog
} // namespace os
