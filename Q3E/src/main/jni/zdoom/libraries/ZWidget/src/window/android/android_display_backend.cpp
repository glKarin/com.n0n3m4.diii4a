#include "android_display_backend.h"
#include "android_display_window.h"
#include "window/window.h"
#include <stdexcept>
#include <dlfcn.h>

extern int screen_width;
extern int screen_height;

SDL2DisplayBackend::SDL2DisplayBackend()
{
}

std::unique_ptr<DisplayWindow> SDL2DisplayBackend::Create(DisplayWindowHost* windowHost, DisplayWindow* owner, RenderAPI renderAPI, struct WindowParams params)
{
	return std::make_unique<SDL2DisplayWindow>(windowHost, static_cast<SDL2DisplayWindow*>(owner), renderAPI, UIScale, params);
}

void SDL2DisplayBackend::ProcessEvents()
{
	SDL2DisplayWindow::ProcessEvents();
}

void SDL2DisplayBackend::RunLoop()
{
	SDL2DisplayWindow::RunLoop();
}

void SDL2DisplayBackend::ExitLoop()
{
	SDL2DisplayWindow::ExitLoop();
}

Size SDL2DisplayBackend::GetScreenSize()
{
	return Size(screen_width / UIScale, screen_height / UIScale);
}

void* SDL2DisplayBackend::StartTimer(int timeoutMilliseconds, std::function<void()> onTimer)
{
	return SDL2DisplayWindow::StartTimer(timeoutMilliseconds, std::move(onTimer));
}

void SDL2DisplayBackend::StopTimer(void* timerID)
{
	SDL2DisplayWindow::StopTimer(timerID);
}
