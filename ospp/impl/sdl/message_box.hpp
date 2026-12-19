#pragma once

#include "../../message_box.h"

#include "config.hpp"

namespace os
{
namespace message_box
{
namespace detail
{
namespace sdl
{
inline auto to_flags(kind type) noexcept -> SDL_MessageBoxFlags
{
	switch(type)
	{
		case kind::error:
			return SDL_MESSAGEBOX_ERROR;
		case kind::warning:
			return SDL_MESSAGEBOX_WARNING;
		case kind::information:
		default:
			return SDL_MESSAGEBOX_INFORMATION;
	}
}

inline auto show(kind type, const std::string& title, const std::string& message) noexcept -> bool
{
	return SDL_ShowSimpleMessageBox(to_flags(type), title.c_str(), message.c_str(), nullptr);
}

inline auto ask(kind type, const std::string& title, const std::string& message, const std::vector<button>& buttons) noexcept
	-> int
{
	std::vector<SDL_MessageBoxButtonData> data;
	data.reserve(buttons.size());
	for(const auto& b : buttons)
	{
		SDL_MessageBoxButtonFlags flags = 0;
		if(b.is_return_default)
		{
			flags |= SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT;
		}
		if(b.is_escape_default)
		{
			flags |= SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT;
		}
		data.push_back({flags, b.id, b.text.c_str()});
	}

	SDL_MessageBoxData box{};
	box.flags = to_flags(type) | SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT;
	box.title = title.c_str();
	box.message = message.c_str();
	box.numbuttons = static_cast<int>(data.size());
	box.buttons = data.data();

	int pressed = -1;
	return SDL_ShowMessageBox(&box, &pressed) ? pressed : -1;
}
} // namespace sdl
} // namespace detail
} // namespace message_box
} // namespace os
