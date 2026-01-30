#define _WIN32_WINNT 0x0501
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>

#define ID_TRAY_APP_ICON    1001
#define ID_TRAY_EXIT        1002
#define WM_TRAYICON         (WM_USER + 1)
#define CLICK_THRESHOLD     52

HHOOK hMouseHook;
DWORD lastClickTime = 0;
NOTIFYICONDATA nid;

LRESULT CALLBACK LowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
	if (nCode == HC_ACTION && wParam == WM_LBUTTONDOWN) {
		DWORD currentTime = GetTickCount();
		if (currentTime - lastClickTime < CLICK_THRESHOLD) {
			return 1; // ignore click
		}
		lastClickTime = currentTime;
	}
	return CallNextHookEx(hMouseHook, nCode, wParam, lParam);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
	switch (message) {
		case WM_TRAYICON:
			if (lParam == WM_RBUTTONUP) {
				POINT curPoint;
				GetCursorPos(&curPoint);
				HMENU hMenu = CreatePopupMenu();
				AppendMenu(hMenu, MF_STRING, ID_TRAY_EXIT, "Exit");
				SetForegroundWindow(hWnd);
				TrackPopupMenu(hMenu, TPM_BOTTOMALIGN | TPM_LEFTALIGN, curPoint.x, curPoint.y, 0, hWnd, NULL);
				DestroyMenu(hMenu);
			}
			break;
		case WM_COMMAND:
			if (LOWORD(wParam) == ID_TRAY_EXIT) {
				PostQuitMessage(0);
			}
			break;
		case WM_DESTROY:
			Shell_NotifyIcon(NIM_DELETE, &nid);
			PostQuitMessage(0);
			break;
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

int main() {
	HINSTANCE hInstance = GetModuleHandle(NULL);
	
	// virtual window class
	WNDCLASS wc = {0};
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.lpszClassName = "TrayAppClass";
	RegisterClass(&wc);

	HWND hWnd = CreateWindow("TrayAppClass", NULL, 0, 0, 0, 0, 0, NULL, NULL, hInstance, NULL);

	// tray icon setup
	nid.cbSize = sizeof(NOTIFYICONDATA);
	nid.hWnd = hWnd;
	nid.uID = ID_TRAY_APP_ICON;
	nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
	nid.uCallbackMessage = WM_TRAYICON;
	nid.hIcon = LoadIcon(NULL, IDI_APPLICATION); // default icon
	strcpy(nid.szTip, "DoubleClickFix App");
	
	Shell_NotifyIcon(NIM_ADD, &nid);

	// mouse hook start
	hMouseHook = SetWindowsHookEx(WH_MOUSE_LL, LowLevelMouseProc, hInstance, 0);

	// message-loop
	MSG msg;
	while (GetMessage(&msg, NULL, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	// mouse hook stop
	UnhookWindowsHookEx(hMouseHook);
	Shell_NotifyIcon(NIM_DELETE, &nid);

	return 0;
}