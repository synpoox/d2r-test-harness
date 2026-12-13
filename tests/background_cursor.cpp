// No game, input injection or desktop changes. A message-only window supplies the client origin.
#include "../src/background_cursor.h"

int main() {
	const HWND window = CreateWindowW(L"STATIC", L"", 0, 10, 20, 100, 100, HWND_MESSAGE, nullptr, nullptr, nullptr);
	POINT outside{-1, -1};
	if (!window || !ClientToScreen(window, &outside)) {
		return 1;
	}
	const HWND other = GetDesktopWindow();
	using harness::AllowDesktopMouse;
	if (AllowDesktopMouse(nullptr, nullptr, false, false) || AllowDesktopMouse(window, other, false, false) ||
	    AllowDesktopMouse(window, window, false, true) || AllowDesktopMouse(window, window, true, false) ||
	    AllowDesktopMouse(window, other, true, true) || !AllowDesktopMouse(window, window, false, false)) {
		return 6;
	}
	harness::BackgroundCursor cursor;
	const auto reads = [&](LONG x, LONG y) {
		POINT p{};
		return cursor.read(window, &p) && p.x == x && p.y == y;
	};
	if (!reads(outside.x, outside.y)) {
		return 2;
	}
	cursor.move(-1000, 234);
	if (!reads(-1000, 234) || !reads(-1000, 234)) {
		return 3;
	}
	cursor.move(0, 0);
	if (!reads(0, 0)) {
		return 4;
	}
	cursor.reset();
	if (!reads(outside.x, outside.y)) {
		return 5;
	}
	DestroyWindow(window);
	return 0;
}
