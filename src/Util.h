#pragma once

// Catching errors before they reach the game.

namespace charidfix
{
	// An exception that escapes into the game terminates it. Everything the
	// game or SKSE calls (messages, event sinks, the hook) runs through this,
	// which logs instead.
	template <class F>
	void Guarded(std::string_view a_where, F&& a_fn) noexcept
	{
		try {
			std::forward<F>(a_fn)();
		} catch (const std::exception& e) {
			logger::error("{}: unexpected error: {}", a_where, e.what());
		} catch (...) {
			logger::error("{}: unexpected error", a_where);
		}
	}
}
