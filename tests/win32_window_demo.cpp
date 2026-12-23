// Minimal Win32 window using the C++ compiler/runtime.  No GDI calls,
// no input handling, no painting.
// Build:
//   x86_64-w64-mingw32-g++ -O2 -mwindows -static -static-libgcc \
//     -static-libstdc++ -o build-win/win32_window_demo_cpp.exe \
//     tests/win32_window_demo.cpp -luser32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
  return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int)
{
  WNDCLASSA wc = {0};
  wc.lpfnWndProc = WndProc;
  wc.hInstance = instance;
  wc.lpszClassName = "Win32WindowDemoCpp";

  if (!RegisterClassA(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
    return 1;

  HWND hwnd = CreateWindowExA(0, wc.lpszClassName, "Win32 window demo (C++)",
                              WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                              CW_USEDEFAULT, CW_USEDEFAULT, 480, 240,
                              NULL, NULL, instance, NULL);
  if (!hwnd)
    return 2;

  ShowWindow(hwnd, SW_SHOW);

  MSG msg;
  while (GetMessageA(&msg, NULL, 0, 0) > 0)
  {
    TranslateMessage(&msg);
    DispatchMessageA(&msg);
  }
  return 0;
}
