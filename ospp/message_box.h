#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace os
{
namespace message_box
{
enum class kind : uint8_t
{
	error,
	warning,
	information
};

/// A button of a message box that @ref ask shows.
struct button
{
	/// What @ref ask returns when the user presses this button.
	int id{};
	/// The button's label.
	std::string text;
	/// Whether Return presses this button.
	bool is_return_default{};
	/// Whether Escape, or closing the box, presses this button.
	bool is_escape_default{};
};

/// Shows a message box with an OK button and waits until the user closes it. Returns false when the
/// backend cannot show one.
auto show(kind type, const std::string& title, const std::string& message) noexcept -> bool;

/// Shows a message box with @p buttons, placed left to right, and waits until the user presses one. The system
/// draws it, so it shows also when the application's own rendering cannot. Call it on the main thread. On Windows
/// the buttons fit their labels when the executable's manifest asks for the common controls version 6.
/// @return The id of the button pressed; closing the box presses the Escape button. -1 when the box is closed and
/// no button is the Escape one, when @p buttons is empty or when the backend cannot show a box.
auto ask(kind type, const std::string& title, const std::string& message, const std::vector<button>& buttons) noexcept
	-> int;
} // namespace message_box
} // namespace os
