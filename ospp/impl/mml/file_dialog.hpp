#pragma once

#include "../../file_dialog.h"

namespace os
{
namespace file_dialog
{
namespace detail
{
namespace mml
{
/// MML has no file dialogs.
inline auto get_unsupported_result() -> result
{
	return {outcome::failed, {}, "The MML backend has no file dialogs."};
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
} // namespace mml
} // namespace detail
} // namespace file_dialog
} // namespace os
