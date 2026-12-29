#pragma once

#include "../../file_dialog.h"
#include "../../message_box.h"

#include "config.hpp"
#include "error.hpp"
#include "event.hpp"

#include <algorithm>
#include <atomic>
#include <deque>
#include <memory>
#include <utility>

namespace os
{
namespace file_dialog
{
namespace detail
{
namespace sdl
{
constexpr Uint32 WAIT_INTERVAL_MS = 5;
#if defined(SDL_PLATFORM_WINDOWS)
constexpr char SEPARATOR = '\\';
#else
constexpr char SEPARATOR = '/';
#endif

/// What a dialog was asked and answered. The dialog holds it as well as the function that waits for it: it can answer
/// after the wait ended.
struct request
{
	/// SDL reads the filters until the dialog answers. They point at the texts, which a deque never moves.
	std::deque<std::string> filter_texts;
	std::vector<SDL_DialogFileFilter> filters;
	result answer;
	/// Set last, by whichever thread the system answers on.
	std::atomic<bool> is_answered{false};
};
using shared_request = std::shared_ptr<request>;

/// SDL calls this once for every dialog.
inline void SDLCALL on_answer(void* user_data, const char* const* paths, int /*filter*/)
{
	const std::unique_ptr<shared_request> held(static_cast<shared_request*>(user_data));
	request& asked = **held;
	if(paths == nullptr)
	{
		asked.answer.error = ::os::detail::sdl::last_error();
	}
	else
	{
		// zenity gives an empty path when it was closed.
		for(; *paths != nullptr && **paths != '\0'; ++paths)
		{
			asked.answer.paths.emplace_back(*paths);
		}
		asked.answer.type = asked.answer.paths.empty() ? outcome::cancelled : outcome::picked;
	}
	asked.is_answered = true;
}

/// The extensions as SDL reads them: "png;jpg", or "*" for every file.
inline auto to_pattern(const filter& f) -> std::string
{
	std::string pattern;
	for(const auto& extension : f.extensions)
	{
		pattern += pattern.empty() ? extension : ";" + extension;
	}
	return pattern.empty() ? "*" : pattern;
}

inline void set_filters(request& asked, const std::vector<filter>& filters)
{
	for(const auto& f : filters)
	{
		asked.filter_texts.push_back(f.name);
		const char* name = asked.filter_texts.back().c_str();
		asked.filter_texts.push_back(to_pattern(f));
		asked.filters.push_back({name, asked.filter_texts.back().c_str()});
#if defined(SDL_PLATFORM_MACOS)
		// The panel has no choice of filters: it shows what all of them name together, so it gets the first alone.
		break;
#endif
	}
}

inline auto is_folder(const std::string& path) -> bool
{
	SDL_PathInfo info{};
	return !path.empty() && SDL_GetPathInfo(path.c_str(), &info) && info.type == SDL_PATHTYPE_DIRECTORY;
}

/// The location as every system's dialog reads it: a separator ends a folder, else its name is taken for a file's, and
/// the folder exists. Windows reads its own separator only.
inline auto to_location(std::string location, bool is_save) -> std::string
{
	std::replace(location.begin(), location.end(), '/', SEPARATOR);
	if(is_folder(location))
	{
		return location.back() == SEPARATOR ? location : location + SEPARATOR;
	}
	const std::string folder = location.substr(0, location.find_last_of(SEPARATOR) + 1);
	if(!folder.empty() && !is_folder(folder))
	{
		return {};
	}
	return is_save ? location : folder;
}

/// The window a dialog belongs to, so that it stays in front of it.
inline auto get_parent() -> SDL_Window*
{
#if defined(SDL_PLATFORM_MACOS)
	// A dialog without a window runs until it is answered. SDL gives no answer for one in a window that is ended in
	// another way than by its buttons.
	return nullptr;
#else
	return SDL_GetKeyboardFocus();
#endif
}

/// Whether the user closes the application or the dialog's window: any window when it has none.
inline auto is_closing(const SDL_Event& e, SDL_WindowID parent) -> bool
{
	return e.type == SDL_EVENT_QUIT ||
		   (e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && (parent == 0 || e.window.windowID == parent));
}

/// Takes the system's events for os::poll_event to give out later, and returns whether one of them closes the
/// application or the dialog's window. The mouse's moves are dropped, as thousands can come while a dialog is open.
inline auto take_events(SDL_WindowID parent) -> bool
{
	bool is_closed = false;
	SDL_Event e{};
	while(SDL_PollEvent(&e))
	{
		is_closed = is_closed || is_closing(e, parent);
		if(e.type != SDL_EVENT_MOUSE_MOTION)
		{
			push_event(::os::detail::sdl::to_event(e));
		}
	}
	return is_closed;
}

/// Waits for the dialog's answer. The systems answer through the event loop or on a thread of their own, and a
/// Windows dialog sends messages to its window. A dialog whose process was lost never answers: closing the window
/// ends the wait.
inline auto wait_for_answer(const shared_request& asked, SDL_Window* parent) -> result
{
	const SDL_WindowID id = parent != nullptr ? SDL_GetWindowID(parent) : 0;
	while(!asked->is_answered)
	{
		if(take_events(id))
		{
			return {outcome::cancelled, {}, {}};
		}
		SDL_Delay(WAIT_INTERVAL_MS);
	}
	return std::move(asked->answer);
}

inline auto run(SDL_FileDialogType type, const options& opts) -> result
{
	const auto asked = std::make_shared<request>();
	set_filters(*asked, opts.filters);
	SDL_Window* parent = get_parent();
	const bool is_save = type == SDL_FILEDIALOG_SAVEFILE;
	const std::string location = to_location(opts.location, is_save);

	const SDL_PropertiesID props = SDL_CreateProperties();
	SDL_SetPointerProperty(props, SDL_PROP_FILE_DIALOG_WINDOW_POINTER, parent);
	SDL_SetBooleanProperty(props, SDL_PROP_FILE_DIALOG_MANY_BOOLEAN, opts.allow_many && !is_save);
	if(!opts.title.empty())
	{
		SDL_SetStringProperty(props, SDL_PROP_FILE_DIALOG_TITLE_STRING, opts.title.c_str());
	}
	if(!location.empty())
	{
		SDL_SetStringProperty(props, SDL_PROP_FILE_DIALOG_LOCATION_STRING, location.c_str());
	}
	if(!asked->filters.empty())
	{
		SDL_SetPointerProperty(props, SDL_PROP_FILE_DIALOG_FILTERS_POINTER, asked->filters.data());
		SDL_SetNumberProperty(props, SDL_PROP_FILE_DIALOG_NFILTERS_NUMBER, static_cast<Sint64>(asked->filters.size()));
	}
	SDL_ShowFileDialogWithProperties(type, on_answer, new shared_request(asked), props);
	SDL_DestroyProperties(props);
	return wait_for_answer(asked, parent);
}

inline auto open_file(const options& opts) -> result
{
	return run(SDL_FILEDIALOG_OPENFILE, opts);
}

/// Whether `path` ends with one of the filter's extensions, in any case.
inline auto has_extension(const std::string& path, const filter& f) -> bool
{
	return std::any_of(f.extensions.begin(),
					   f.extensions.end(),
					   [&path](const std::string& extension)
					   {
						   const std::string ending = "." + extension;
						   return path.size() > ending.size() &&
								  SDL_strcasecmp(path.c_str() + path.size() - ending.size(), ending.c_str()) == 0;
					   });
}

/// Gives a picked file the first filter's extension when it has none of that filter's. Returns whether it did. Not every
/// system's dialog does this.
inline auto add_extension(result& saved, const std::vector<filter>& filters) -> bool
{
#if defined(SDL_PLATFORM_ANDROID)
	// The address names a document that is there already.
	return false;
#else
	const bool has_type = !filters.empty() && !filters.front().extensions.empty();
	if(saved.type != outcome::picked || !has_type || has_extension(saved.paths.front(), filters.front()))
	{
		return false;
	}
	saved.paths.front() += "." + filters.front().extensions.front();
	return true;
#endif
}

/// Whether nothing is at `path`, or the user agrees to replace it.
inline auto can_write(const std::string& path, const std::string& title) -> bool
{
	if(!SDL_GetPathInfo(path.c_str(), nullptr))
	{
		return true;
	}
	constexpr int REPLACE = 1;
	const std::string name = path.substr(path.find_last_of(SEPARATOR) + 1);
	return message_box::ask(message_box::kind::warning,
							title.empty() ? "Save File" : title,
							"\"" + name + "\" already exists. Do you want to replace it?",
							{{REPLACE, "Replace", false, false}, {0, "Cancel", true, true}}) == REPLACE;
}

inline auto save_file(options opts) -> result
{
	while(true)
	{
		result saved = run(SDL_FILEDIALOG_SAVEFILE, opts);
		// The dialog asked about replacing the name without the extension.
		if(!add_extension(saved, opts.filters) || can_write(saved.paths.front(), opts.title))
		{
			return saved;
		}
		opts.location = saved.paths.front();
	}
}

inline auto pick_folder(const options& opts) -> result
{
	return run(SDL_FILEDIALOG_OPENFOLDER, opts);
}
} // namespace sdl
} // namespace detail
} // namespace file_dialog
} // namespace os
