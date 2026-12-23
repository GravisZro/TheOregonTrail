// Minimal Win32 GDI window using the C++ runtime and std::thread/mutex.
// Build:
//   x86_64-w64-mingw32-g++ -O2 -mwindows -static -static-libgcc \
//     -static-libstdc++ -o build-win/win32_gdi_demo_cpp.exe \
//     tests/win32_gdi_demo.cpp -lgdi32 -luser32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <atomic>
#include <mutex>
#include <thread>

namespace
{
std::atomic<bool> g_done{false};
std::mutex g_lock;
long g_ticks = 0;

void worker()
{
  while (!g_done.load())
  {
    {
      std::lock_guard<std::mutex> guard(g_lock);
      ++g_ticks;
    }
    Sleep(100);
  }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
  switch (msg)
  {
    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;

    case WM_KEYDOWN:
      if (wParam == VK_ESCAPE)
        DestroyWindow(hwnd);
      return 0;

    case WM_PAINT:
    {
      PAINTSTRUCT ps;
      HDC dc = BeginPaint(hwnd, &ps);
      RECT rc;
      GetClientRect(hwnd, &rc);
      FillRect(dc, &rc, (HBRUSH)GetStockObject(WHITE_BRUSH));
      SetBkMode(dc, TRANSPARENT);
      SetTextColor(dc, RGB(0, 0, 0));
      DrawTextA(dc, "Win32 GDI C++ demo OK\r\nEsc closes the window",
                -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
      EndPaint(hwnd, &ps);
      return 0;
    }

    default:
      return DefWindowProcA(hwnd, msg, wParam, lParam);
  }
}
} // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int)
{
  std::thread background(worker);

  WNDCLASSA wc = {0};
  wc.lpfnWndProc = WndProc;
  wc.hInstance = instance;
  wc.lpszClassName = "Win32GdiCppDemo";
  wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
  wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

  if (!RegisterClassA(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
  {
    g_done.store(true);
    background.join();
    return 1;
  }

  HWND hwnd = CreateWindowExA(0, wc.lpszClassName, "Win32 GDI C++ demo",
                              WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                              CW_USEDEFAULT, CW_USEDEFAULT, 480, 240,
                              NULL, NULL, instance, NULL);
  if (!hwnd)
  {
    g_done.store(true);
    background.join();
    return 2;
  }

  ShowWindow(hwnd, SW_SHOW);
  UpdateWindow(hwnd);

  MSG msg;
  while (GetMessageA(&msg, NULL, 0, 0) > 0)
  {
    TranslateMessage(&msg);
    DispatchMessageA(&msg);
  }

  g_done.store(true);
  background.join();
  return 0;
}
