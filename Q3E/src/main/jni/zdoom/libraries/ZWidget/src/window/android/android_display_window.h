#pragma once

#include <unordered_map>
#include <atomic>
#include <mutex>
#include <zwidget/window/window.h>
#include <zwidget/window/sdl2nativehandle.h>

class SDL2DisplayWindow : public DisplayWindow
{
public:
    SDL2DisplayWindow(DisplayWindowHost* windowHost, SDL2DisplayWindow* owner, RenderAPI renderAPI, double uiscale, struct WindowParams);
	~SDL2DisplayWindow();

    void SetWindowTitle(const std::string& text) override;
    void SetWindowIcon(const std::vector<std::shared_ptr<Image>>& images) override;
    void SetWindowFrame(const Rect& box) override;
    void SetClientFrame(const Rect& box) override;
    void Show() override;
    void Restore() override;
    void ShowFullscreen() override;
    void ShowMaximized() override;
    void ShowMinimized() override;
    void ShowNormal() override;
    bool IsWindowFullscreen() override;
    void Hide() override;
    void Activate() override;
    void ShowCursor(bool enable) override;
    void LockCursor() override;
    void UnlockCursor() override;
    void CaptureMouse() override;
    void ReleaseMouseCapture() override;
    void Update() override;
    bool GetKeyState(InputKey key) override;
    void SetCursor(StandardCursor cursor) override;

    Rect GetWindowFrame() const override;
    Size GetClientSize() const override;
    int GetPixelWidth() const override;
    int GetPixelHeight() const override;
    double GetDpiScale() const override;

    void PresentBitmap(int width, int height, const uint32_t* pixels) override;

    void SetBorderColor(uint32_t bgra8) override;
    void SetCaptionColor(uint32_t bgra8) override;
    void SetCaptionTextColor(uint32_t bgra8) override;

    std::string GetClipboardText() override;
    void SetClipboardText(const std::string& text) override;

    Point MapFromGlobal(const Point& pos) const override;
    Point MapToGlobal(const Point& pos) const override;

    void* GetNativeHandle() override { return &Handle; }

    std::vector<std::string> GetVulkanInstanceExtensions() override;
    VkSurfaceKHR CreateVulkanSurface(VkInstance instance) override;

    virtual void NotifyWindow() override;

	static void DispatchEvent(const void *event);
	static SDL2DisplayWindow* FindEventWindow(const void *event);

	void OnWindowEvent(const void *event);
	void OnTextInput(const void *event);
	void OnKeyUp(const void *event);
	void OnKeyDown(const void *event);
	void OnMouseButtonUp(const void *event);
	void OnMouseButtonDown(const void *event);
	void OnMouseWheel(const void *event);
	void OnMouseMotion(const void *event);
    void OnJoyButtonUp(const void *event);
    void OnJoyButtonDown(const void *event);
    void OnFileDrop(const void *event);
	void OnPaintEvent();
    static void OnTimerEvent(const void *event);

    InputKey GetMouseButtonKey(const void *event);

	static InputKey ScancodeToInputKey(int keycode);
    static InputKey GameControllerButtonToInputKey(int button);
	static int InputKeyToScancode(InputKey inputkey);

	template<typename T>
	Point GetMousePos(const T& event)
	{
		double uiscale = GetDpiScale();
		return Point(event.x / uiscale, event.y / uiscale);
	}

	static void ProcessEvents();
	static void RunLoop();
	static void ExitLoop();

	static void* StartTimer(int timeoutMilliseconds, std::function<void()> onTimer);
	static void StopTimer(void* timerID);
    static uint32_t ExecTimer(uint32_t interval, void* id);

	DisplayWindowHost* WindowHost = nullptr;
	void* WindowHandle = nullptr; // SDL_Window
    SDL2NativeHandle Handle;
	void* RendererHandle = nullptr; // SDL_Renderer
	void* BackBufferTexture = nullptr; // SDL_Texture
	int BackBufferWidth = 0;
	int BackBufferHeight = 0;

    double UIScale = 1.0;

    bool CursorLocked = false;
    bool isFullscreen = false;
    bool updating = false;

	static bool ExitRunLoop;
	static uint32_t PaintEventNumber;
	static std::unordered_map<int, SDL2DisplayWindow*> WindowList;

    static std::unordered_map<void *, void *> TimerHandles;
    static std::unordered_map<void *, std::function<void()>> Timers;
    static std::atomic<uintptr_t> TimerIDs;
    static std::mutex TimerMutex;
};
