#include "file_dialog.h"

#if defined(SDL_BACKEND)
#include "impl/sdl/file_dialog.hpp"
#ifndef impl
#define impl detail::sdl
#endif
#elif defined(GLFW_BACKEND)
#include "impl/glfw/file_dialog.hpp"
#define impl detail::glfw
#elif defined(MML_BACKEND)
#include "impl/mml/file_dialog.hpp"
#define impl detail::mml
#else
#error "unsupported backend"
#endif

namespace os
{
namespace file_dialog
{
auto open_file(const options& opts) -> result
{
	return impl::open_file(opts);
}

auto save_file(const options& opts) -> result
{
	return impl::save_file(opts);
}

auto pick_folder(const options& opts) -> result
{
	return impl::pick_folder(opts);
}
} // namespace file_dialog
} // namespace os
