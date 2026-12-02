#include <core/types.h>


static void get_instance();
static void register_class();
static void create_window_handle();
static void create_vulkan_surface();


namespace window
{
    void initialize()
    {
        get_instance();
        register_class();
        create_window_handle();
        create_vulkan_surface();
    }


    void show()
    {
        ShowWindow(renderer::window_handle, SW_SHOW);
    }


    b8 process_message()
    {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
                return true;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        return false;
    }
}


static void get_instance()
{
    renderer::window_instance = GetModuleHandleW(nullptr);
}


static void handle_mouse_button(const HWND window_handle, const input::key_t key, const b8 down, const WPARAM wparam)
{
    constexpr WORD mouse_button_mask = MK_LBUTTON | MK_RBUTTON | MK_MBUTTON | MK_XBUTTON1 | MK_XBUTTON2;

    input::set_key_state(key, down);
    if (down && GetCapture() != window_handle)
        SetCapture(window_handle);
    else if (!down && !(GET_KEYSTATE_WPARAM(wparam) & mouse_button_mask) && GetCapture() == window_handle)
        ReleaseCapture();
}


static LRESULT main_window_proc(const HWND window_handle, const UINT message, const WPARAM wparam, const LPARAM lparam) {
    switch (message) {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;

        case WM_KILLFOCUS:
            input::reset_state();
            if (GetCapture() == window_handle)
                ReleaseCapture();
            break;

        case WM_CAPTURECHANGED:
            input::set_key_state(input::mouse_left, false);
            input::set_key_state(input::mouse_right, false);
            input::set_key_state(input::mouse_middle, false);
            input::set_key_state(input::mouse_x1, false);
            input::set_key_state(input::mouse_x2, false);
            return 0;

        case WM_MOUSEMOVE:
            input::mouse_position_x = GET_X_LPARAM(lparam);
            input::mouse_position_y = GET_Y_LPARAM(lparam);
            return 0;
        case WM_MOUSEWHEEL:
            input::mouse_scroll_delta_y += GET_WHEEL_DELTA_WPARAM(wparam);
            return 0;
        case WM_MOUSEHWHEEL:
            input::mouse_scroll_delta_x += GET_WHEEL_DELTA_WPARAM(wparam);
            return 0;
        case WM_LBUTTONDOWN:
            handle_mouse_button(window_handle, input::mouse_left, true, wparam);
            return 0;
        case WM_LBUTTONUP:
            handle_mouse_button(window_handle, input::mouse_left, false, wparam);
            return 0;
        case WM_RBUTTONDOWN:
            handle_mouse_button(window_handle, input::mouse_right, true, wparam);
            return 0;
        case WM_RBUTTONUP:
            handle_mouse_button(window_handle, input::mouse_right, false, wparam);
            return 0;
        case WM_MBUTTONDOWN:
            handle_mouse_button(window_handle, input::mouse_middle, true, wparam);
            return 0;
        case WM_MBUTTONUP:
            handle_mouse_button(window_handle, input::mouse_middle, false, wparam);
            return 0;
        case WM_XBUTTONDOWN:
        case WM_XBUTTONUP:
        {
            const input::key_t key =
                GET_XBUTTON_WPARAM(wparam) == XBUTTON1
                    ? input::mouse_x1
                    : input::mouse_x2;
            handle_mouse_button(window_handle, key, message == WM_XBUTTONDOWN, wparam);
            return TRUE;
        }

        case WM_INPUT:
        {
            RAWINPUT raw;
            UINT size = sizeof(raw);

            const UINT result = GetRawInputData(
                (HRAWINPUT) lparam,
                RID_INPUT,
                &raw,
                &size,
                sizeof(RAWINPUTHEADER)
            );

            if (result == sizeof(RAWINPUT) && raw.header.dwType == RIM_TYPEMOUSE)
            {
                const RAWMOUSE &mouse = raw.data.mouse;

                if (!(mouse.usFlags & MOUSE_MOVE_ABSOLUTE))
                {
                    input::mouse_delta_x += mouse.lLastX;
                    input::mouse_delta_y += mouse.lLastY;
                }
            }
            return DefWindowProcW(window_handle, message, wparam, lparam);
        }
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
        {
            input::set_key_state((u16)wparam, true);
            break;
        }
        case WM_KEYUP:
        case WM_SYSKEYUP:
        {
            input::set_key_state((u16)wparam, false);
            break;
        }

        default: ;
    }
    return DefWindowProcW(window_handle, message, wparam, lparam);
}


static void register_class()
{
    WNDCLASSEXW window_class = {};
    window_class.cbSize = sizeof(WNDCLASSEXW);
    window_class.style = CS_OWNDC | CS_VREDRAW | CS_HREDRAW;
    window_class.lpfnWndProc = main_window_proc;
    window_class.hInstance = renderer::window_instance;
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.lpszClassName = settings::application::name_c16;

    if (!RegisterClassExW(&window_class))
    {
        const u32 last_error = GetLastError();
        if (last_error != ERROR_CLASS_ALREADY_EXISTS)
        {
            logger::critical_error(logger::code::RegisterClassExA, last_error);
        }
    }
}


static void create_window_handle()
{
    u32 ex_style = WS_EX_APPWINDOW;
    u32 style = WS_OVERLAPPEDWINDOW;
    s32 width = settings::window::width;
    s32 height = settings::window::height;
    s32 position_x = settings::window::x_position;
    s32 position_y = settings::window::y_position;

    //TODO:  cap width and height to single monitor

    if (settings::window::fullscreen_mode)
    {
        ex_style = WS_EX_APPWINDOW | WS_EX_TOPMOST;
        style = WS_POPUP;
        width = GetSystemMetrics(SM_CXSCREEN);
        height = GetSystemMetrics(SM_CYSCREEN);
        position_x = 0;
        position_y = 0;
    }
    else
    {
        if (settings::window::x_position == settings::window::default_x_position)
            position_x = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
        if (settings::window::y_position == settings::window::default_y_position)
            position_y = (GetSystemMetrics(SM_CYSCREEN) - height) / 2;
    }

    RECT window_rect;
    window_rect.left = 0;
    window_rect.right = width;
    window_rect.top = 0;
    window_rect.bottom = height;
    AdjustWindowRectEx(&window_rect, style, FALSE, ex_style);

    const auto adjusted_width = window_rect.right - window_rect.left;
    const auto adjusted_height = window_rect.bottom - window_rect.top;

    renderer::window_handle = CreateWindowExW(
        ex_style,
        settings::application::name_c16, settings::application::name_c16,
        style,
        position_x, position_y,
        adjusted_width, adjusted_height,
        nullptr, nullptr,
        renderer::window_instance, nullptr);

    if (!renderer::window_handle)
    {
        logger::critical_error(logger::code::CreateWindowExA, 0);
    }

    renderer::window_width = (u16)width;
    renderer::window_height = (u16)height;
}


static void create_vulkan_surface()
{
    VkWin32SurfaceCreateInfoKHR create_info = {};
    create_info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    create_info.hinstance = renderer::window_instance;
    create_info.hwnd = renderer::window_handle;

    const VkResult result = vulkan::vkCreateWin32SurfaceKHR(renderer::vulkan_instance, &create_info, nullptr, &renderer::window_surface);
    if (result)
    {
        logger::critical_error(logger::code::vkCreateWin32SurfaceKHR, result);
    }
}
