#pragma once

#include <windows.h>

#include <atomic>

namespace harness {

// A window change must not turn a scripted action into a desktop action.
constexpr auto AllowDesktopMouse(HWND game, HWND foreground, bool mouseActive, bool padConnected) noexcept -> bool {
	return game != nullptr && game == foreground && !mouseActive && !padConnected;
}

// D2R moves the cursor to the focused controller widget in screen coordinates.
// Remember that point for the game, independently of the driver's client-space mouse.
class BackgroundCursor {
public:
	void move(int x, int y) noexcept { point.store(POINT{x, y}); }
	void reset() noexcept { point.store(Outside); }

	auto read(HWND window, POINT* out) const noexcept -> bool {
		POINT p = point.load();
		if (p.x == Outside.x && p.y == Outside.y) {
			// Before the first warp, keep hover off the previous mouse target.
			p = POINT{-1, -1};
			if (!ClientToScreen(window, &p)) {
				return false;
			}
		}
		*out = p;
		return true;
	}

private:
	static constexpr POINT Outside{LONG_MIN, LONG_MIN};
	std::atomic<POINT> point{Outside};
};

}  // namespace harness
