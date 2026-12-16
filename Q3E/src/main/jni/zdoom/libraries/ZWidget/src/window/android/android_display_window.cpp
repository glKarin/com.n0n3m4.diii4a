#include "android_display_window.h"

#include <stdexcept>
#include <atomic>
#include <mutex>

#include <android/native_window.h>
#include <android/native_window_jni.h>
#include "../../../../ZVulkan/include/vulkan/vulkan.h"

#define EVENT_NOTIFY_WINDOW SDL_USEREVENT + 100

uint32_t SDL2DisplayWindow::PaintEventNumber = 0xffffffff;
bool SDL2DisplayWindow::ExitRunLoop;
std::unordered_map<int, SDL2DisplayWindow*> SDL2DisplayWindow::WindowList;

extern int screen_width;
extern int screen_height;
extern void Android_GrabMouseCursor(bool grabIt);
extern void Android_SetClipboardData(const char *text);
extern char * Android_GetClipboardData(void);
extern int Android_PollEvents(int num);

static SDL2DisplayWindow *window_instance;

#define CheckInitSDL()

SDL2DisplayWindow::SDL2DisplayWindow(DisplayWindowHost* windowHost, SDL2DisplayWindow* owner, RenderAPI renderAPI, double uiscale, struct WindowParams params) : WindowHost(windowHost), UIScale(uiscale)
{
	WindowList[0] = this;
}

SDL2DisplayWindow::~SDL2DisplayWindow()
{
    UnlockCursor();

    WindowList.erase(WindowList.find(0));
}

std::vector<std::string> SDL2DisplayWindow::GetVulkanInstanceExtensions()
{
    std::vector<std::string> result;
    return result;
}

VkSurfaceKHR SDL2DisplayWindow::CreateVulkanSurface(VkInstance instance)
{
    VkSurfaceKHR surfaceHandle = {};
    VkAndroidSurfaceCreateInfoKHR createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
    createInfo.pNext = nullptr;
    createInfo.flags = 0;
    createInfo.window = (ANativeWindow *)WindowHost; // pointer of ANativeWindow
    VkResult result = vkCreateAndroidSurfaceKHR(instance, &createInfo, nullptr, &surfaceHandle);
    printf("Create Android Vulkan surface......%s\n", result == VK_SUCCESS ? "success" : "fail");
    return surfaceHandle;
}

void SDL2DisplayWindow::NotifyWindow()
{
}

void SDL2DisplayWindow::SetWindowTitle(const std::string& text)
{
}

void SDL2DisplayWindow::SetWindowIcon(const std::vector<std::shared_ptr<Image>>& images)
{
    // To do: call SDL_SetWindowIcon for the highest resolution image (or maybe the first 32x32 or higher? not sure what is best here)
    // To do: when this is upgraded to SDL3, call SDL_AddSurfaceAlternateImage for all the images
}

void SDL2DisplayWindow::SetWindowFrame(const Rect& box)
{
	// SDL2 doesn't really seem to have an API for this.
	// The docs aren't clear what you're setting when calling SDL_SetWindowSize.
	SetClientFrame(box);
}

void SDL2DisplayWindow::SetClientFrame(const Rect& box)
{
	// Is there a way to set both in one call?

    double uiscale = GetDpiScale();
    int x = (int)std::round(box.x * uiscale);
    int y = (int)std::round(box.y * uiscale);
    int w = (int)std::round(box.width * uiscale);
    int h = (int)std::round(box.height * uiscale);
}

void SDL2DisplayWindow::Show()
{
    Update();
    ProcessEvents();
}

void SDL2DisplayWindow::Restore()
{
}

void SDL2DisplayWindow::ShowFullscreen()
{
    isFullscreen = true;
}

void SDL2DisplayWindow::ShowMaximized()
{
}

void SDL2DisplayWindow::ShowMinimized()
{
}

void SDL2DisplayWindow::ShowNormal()
{
    isFullscreen = false;
}

bool SDL2DisplayWindow::IsWindowFullscreen()
{
    return isFullscreen;
}

void SDL2DisplayWindow::Hide()
{
}

void SDL2DisplayWindow::Activate()
{
}

void SDL2DisplayWindow::ShowCursor(bool enable)
{
	Android_GrabMouseCursor(!enable);
}

void SDL2DisplayWindow::LockCursor()
{
    if (!CursorLocked)
    {
        Android_GrabMouseCursor(true);
        CursorLocked = true;
    }
}

void SDL2DisplayWindow::UnlockCursor()
{
    if (CursorLocked)
    {
        Android_GrabMouseCursor(false);
        CursorLocked = false;
    }
}

void SDL2DisplayWindow::CaptureMouse()
{
}

void SDL2DisplayWindow::ReleaseMouseCapture()
{
}

void SDL2DisplayWindow::SetCursor(StandardCursor cursor)
{
}

void SDL2DisplayWindow::Update()
{
    //if (updating) return;
}

bool SDL2DisplayWindow::GetKeyState(InputKey key)
{
	return false;
//	int numkeys = 0;
//	const Uint8* state = SDL_GetKeyboardState(&numkeys);
//	if (!state) return false;
//
//	SDL_Scancode index = InputKeyToScancode(key);
//	return (index < numkeys) ? state[index] != 0 : false;
}

Rect SDL2DisplayWindow::GetWindowFrame() const
{
	int x = 0;
	int y = 0;
	int w = screen_width;
	int h = screen_height;
    double uiscale = GetDpiScale();
    return Rect::xywh(x / uiscale, y / uiscale, w / uiscale, h / uiscale);
}

Point SDL2DisplayWindow::MapFromGlobal(const Point& pos) const
{
    int x = 0;
    int y = 0;
    double uiscale = GetDpiScale();
    return Point(pos.x - x / uiscale, pos.y - y / uiscale);
}

Point SDL2DisplayWindow::MapToGlobal(const Point& pos) const
{
    int x = 0;
    int y = 0;
    double uiscale = GetDpiScale();
    return Point(pos.x + x / uiscale, pos.y + y / uiscale);
}

Size SDL2DisplayWindow::GetClientSize() const
{
	int w = screen_width;
	int h = screen_height;
	double uiscale = GetDpiScale();
	return Size(w / uiscale, h / uiscale);
}

int SDL2DisplayWindow::GetPixelWidth() const
{
	return screen_width;
}

int SDL2DisplayWindow::GetPixelHeight() const
{
	return screen_height;
}

double SDL2DisplayWindow::GetDpiScale() const
{
	// SDL2 doesn't really support this properly. SDL_GetDisplayDPI returns the wrong information according to the docs.
	return 1.0;
}

void SDL2DisplayWindow::PresentBitmap(int width, int height, const uint32_t* pixels)
{
}

void SDL2DisplayWindow::SetBorderColor(uint32_t bgra8)
{
	// SDL doesn't have this
}

void SDL2DisplayWindow::SetCaptionColor(uint32_t bgra8)
{
	// SDL doesn't have this
}

void SDL2DisplayWindow::SetCaptionTextColor(uint32_t bgra8)
{
	// SDL doesn't have this
}

std::string SDL2DisplayWindow::GetClipboardText()
{
	char* buffer = Android_GetClipboardData();
	if (!buffer)
		return {};
	std::string text = buffer;
	free(buffer);
	return text;
}

void SDL2DisplayWindow::SetClipboardText(const std::string& text)
{
	Android_SetClipboardData(text.c_str());
}

void SDL2DisplayWindow::ProcessEvents()
{
	while (Android_PollEvents(1) != 0)
	{
		// DispatchEvent(event);
	}
}

void SDL2DisplayWindow::RunLoop()
{
    ExitRunLoop = false;
	while (!ExitRunLoop)
	{
		int result = Android_PollEvents(1);
		if (result == 1)
			DispatchEvent(0);
	}
}

void SDL2DisplayWindow::ExitLoop()
{
	ExitRunLoop = true;
}

std::unordered_map<void *, std::function<void()>> SDL2DisplayWindow::Timers;
std::unordered_map<void *, void *> SDL2DisplayWindow::TimerHandles;
std::atomic<uintptr_t> SDL2DisplayWindow::TimerIDs{0};
std::mutex SDL2DisplayWindow::TimerMutex;
uint32_t TimerEventID = 0;

uint32_t SDL2DisplayWindow::ExecTimer(uint32_t interval, void* execID)
{
    return 0;
}

void* SDL2DisplayWindow::StartTimer(int timeoutMilliseconds, std::function<void()> onTimer)
{
	// To do: implement timers

	return nullptr;
}

void SDL2DisplayWindow::StopTimer(void* timerID)
{
	// To do: implement timers
}

SDL2DisplayWindow* SDL2DisplayWindow::FindEventWindow(const void *event)
{
	return window_instance;
}

void SDL2DisplayWindow::DispatchEvent(const void *event)
{
	SDL2DisplayWindow* window = FindEventWindow(event);
	if (!window) return;
}

void SDL2DisplayWindow::OnWindowEvent(const void *event)
{
}

void SDL2DisplayWindow::OnTextInput(const void *event)
{
}

void SDL2DisplayWindow::OnJoyButtonUp(const void *event)
{
}

void SDL2DisplayWindow::OnJoyButtonDown(const void *event)
{
}

void SDL2DisplayWindow::OnKeyUp(const void *event)
{
}

void SDL2DisplayWindow::OnKeyDown(const void *event)
{
}

void SDL2DisplayWindow::OnFileDrop(const void *event)
{
}

InputKey SDL2DisplayWindow::GetMouseButtonKey(const void *event)
{
	return InputKey::LeftMouse;
}

void SDL2DisplayWindow::OnMouseButtonUp(const void *event)
{
}

void SDL2DisplayWindow::OnMouseButtonDown(const void *event)
{
}

void SDL2DisplayWindow::OnMouseWheel(const void *event)
{
}

void SDL2DisplayWindow::OnMouseMotion(const void *event)
{
}

void SDL2DisplayWindow::OnPaintEvent()
{
    updating = false;
}

void SDL2DisplayWindow::OnTimerEvent(const void *event)
{
}

InputKey SDL2DisplayWindow::ScancodeToInputKey(int keycode)
{
	return static_cast<InputKey>(keycode);
}

InputKey SDL2DisplayWindow::GameControllerButtonToInputKey(int button)
{
    return InputKey::None;
}

int SDL2DisplayWindow::InputKeyToScancode(InputKey inputkey)
{
	return static_cast<int>(inputkey);
}
