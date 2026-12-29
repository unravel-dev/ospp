#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace os
{
/// The system's dialogs that ask for a file or a folder. Call them on the main thread. They wait until the user
/// answered. The events that come meanwhile are there to poll afterwards, all but the mouse's moves.
namespace file_dialog
{
/// A choice of the files a dialog shows.
struct filter
{
	/// What the user reads, as "Images".
	std::string name;
	/// The extensions without their dot, as "png". Letters, digits, '-', '_' and '.' only. Every file when empty.
	std::vector<std::string> extensions;
};

struct options
{
	/// The system's own title when empty.
	std::string title;
	/// The folder the dialog starts in, or a file: a save dialog suggests its name, the others start in its folder.
	/// The system chooses where to start when this is empty or its folder is not there.
	std::string location;
	/// The first one is chosen at the start, and is the only one on macOS. A folder dialog has none.
	std::vector<filter> filters;
	/// Whether more than one file or folder can be picked. A save dialog takes one.
	bool allow_many{};
};

enum class outcome : uint8_t
{
	picked,
	/// The user closed the dialog, or the window it belongs to.
	cancelled,
	/// The system showed no dialog, or lost its answer.
	failed
};

struct result
{
	outcome type{outcome::failed};
	/// What was picked, as full paths in UTF-8. Android gives content:// addresses.
	std::vector<std::string> paths;
	/// Why it failed.
	std::string error;
};

/// Asks for files that exist.
auto open_file(const options& opts) -> result;

/// Asks where to save a file. A name without one of the first filter's extensions gets the first of them. The user is
/// asked before a file that exists is picked.
auto save_file(const options& opts) -> result;

/// Asks for a folder.
auto pick_folder(const options& opts) -> result;
} // namespace file_dialog
} // namespace os
