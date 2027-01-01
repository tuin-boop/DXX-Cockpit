/*
 * This file is part of the DXX-Rebirth project <https://github.com/dxx-rebirth/dxx-rebirth/>.
 * It is copyright by its individual contributors, as recorded in the
 * project's Git history.  See COPYING.txt at the top level for license
 * terms and a link to the Git history.
 */
/*
 *  messagebox.c
 *  d1x-rebirth
 *
 *  Display an error or warning messagebox using the OS's window server.
 *
 */

#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include "d2_pack.h"
#include <bit>
#include <SDL.h>
#include <SDL_syswm.h>
#include "cockpit_photo.h"
#include "window.h"
#include "event.h"
#include "messagebox.h"

namespace dcx {

static void display_win32_alert(const char *message, int error)
{
	// Handle Descent's windows properly
	if (const auto wind = window_get_front())
		wind->send_event(d_event{event_type::window_deactivated});

	int fullscreen = (grd_curscreen && gr_check_fullscreen());
	if (fullscreen)
		gr_toggle_fullscreen();

	MessageBox(NULL, message, error?"Sorry, a critical error has occurred.":"Attention!", error?MB_OK|MB_ICONERROR:MB_OK|MB_ICONWARNING);

	if (const auto wind = window_get_front())
		wind->send_event(d_event{event_type::window_activated});
	if (!error && fullscreen)
		gr_toggle_fullscreen();
}

void msgbox_warning(const std::span<const char> message)
{
	display_win32_alert(message.data(), 0);
}

void msgbox_error(const char *message)
{
	display_win32_alert(message, 1);
}

}

std::string pyro::pick_photo()
{
    std::wstring name(32768,L'\0');
    SDL_SysWMinfo info{};
    SDL_VERSION(&info.version);
    auto *window=dcx::g_pRebirthSDLMainWindow;
    OPENFILENAMEW dialog{};
    dialog.lStructSize=sizeof(dialog);
    if(SDL_GetWindowWMInfo(window,&info))dialog.hwndOwner=info.info.win.window;
    dialog.lpstrTitle=L"Choose cockpit media";
    dialog.lpstrFilter=L"Cockpit media\0*.png;*.mp4;*.webm;*.mp3\0Video\0*.mp4;*.webm\0Music\0*.mp3\0PNG images\0*.png\0";
    dialog.lpstrFile=name.data();
    dialog.nMaxFile=name.size();
    dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY;
    auto module=LoadLibraryExW(L"comdlg32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!module)return {};
    const auto open=std::bit_cast<decltype(&GetOpenFileNameW)>(GetProcAddress(module,"GetOpenFileNameW"));
    const auto grab=SDL_GetWindowGrab(window),relative=SDL_GetRelativeMouseMode();
    const int cursor=SDL_ShowCursor(SDL_QUERY);
    SDL_SetRelativeMouseMode(SDL_FALSE);
    SDL_SetWindowGrab(window,SDL_FALSE);
    SDL_ShowCursor(SDL_ENABLE);
    const bool ok=open && open(&dialog);
    FreeLibrary(module);
    SDL_SetWindowGrab(window,grab);
    SDL_SetRelativeMouseMode(relative);
    SDL_ShowCursor(cursor);
    if(!ok)return {};
    const int bytes=WideCharToMultiByte(CP_UTF8,0,name.c_str(),-1,nullptr,0,nullptr,nullptr);
    if(bytes<=1)return {};
    std::string path(bytes,0);
    WideCharToMultiByte(CP_UTF8,0,name.c_str(),-1,path.data(),bytes,nullptr,nullptr);
    path.pop_back();
    return path;
}

#include "cockpit_media.inc"


std::string d2pack::pick_folder()
{
    auto *window=dcx::g_pRebirthSDLMainWindow;
    SDL_SysWMinfo info{};SDL_VERSION(&info.version);
    BROWSEINFOW b{};
    if(SDL_GetWindowWMInfo(window,&info))b.hwndOwner=info.info.win.window;
    b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE|BIF_NONEWFOLDERBUTTON;
    b.lpszTitle=L"Choose the Descent II folder containing DESCENT2.HAM";
    std::wstring path(MAX_PATH,L'\0');
    auto grab=SDL_GetWindowGrab(window),relative=SDL_GetRelativeMouseMode();
    int cursor=SDL_ShowCursor(SDL_QUERY);
    SDL_SetRelativeMouseMode(SDL_FALSE);SDL_SetWindowGrab(window,SDL_FALSE);SDL_ShowCursor(SDL_ENABLE);
    static auto ole=LoadLibraryExW(L"ole32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!ole)return {};
    static auto init=std::bit_cast<decltype(&CoInitializeEx)>(GetProcAddress(ole,"CoInitializeEx"));
    static auto free_item=std::bit_cast<decltype(&CoTaskMemFree)>(GetProcAddress(ole,"CoTaskMemFree"));
    static auto finish=std::bit_cast<decltype(&CoUninitialize)>(GetProcAddress(ole,"CoUninitialize"));
    if(!init || !free_item || !finish)return {};
    const auto hr=init(nullptr,COINIT_APARTMENTTHREADED);
    if(auto item=SHBrowseForFolderW(&b)){
        if(!SHGetPathFromIDListW(item,path.data()))path[0]=0;
        free_item(item);
    }
    if(SUCCEEDED(hr))finish();
    SDL_SetWindowGrab(window,grab);SDL_SetRelativeMouseMode(relative);SDL_ShowCursor(cursor);
    if(!path[0])return {};
    const auto n=WideCharToMultiByte(CP_UTF8,0,path.data(),-1,nullptr,0,nullptr,nullptr);
    if(n<=1)return {};
    std::string result(n,0);
    WideCharToMultiByte(CP_UTF8,0,path.data(),-1,result.data(),n,nullptr,nullptr);
    result.pop_back();return result;
}
