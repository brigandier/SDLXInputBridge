# Preserve the game's shutdown message while HIDAPI pumps its notification window.
set(sdl_hidapi_source "${sdl_source_root}/src/hidapi/SDL_hidapi.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${sdl_hidapi_source}")
file(READ "${sdl_hidapi_source}" sdl_hidapi_contents)
set(sdl_hidapi_old [=[    while (PeekMessage(&msg, SDL_HIDAPI_discovery.m_hwndMsg, 0, 0, PM_NOREMOVE)) {
                if (GetMessageA(&msg, SDL_HIDAPI_discovery.m_hwndMsg, 0, 0) != 0) {
                    TranslateMessage(&msg);
                    DispatchMessage(&msg);
                }
            }]=])
set(sdl_hidapi_new [=[    while (PeekMessageA(&msg, SDL_HIDAPI_discovery.m_hwndMsg, 0, 0, PM_REMOVE)) {
                // SDL XInput Bridge: WM_QUIT can match even with a window filter.
                if (msg.message == WM_QUIT) {
                    PostQuitMessage((int)msg.wParam);
                    break;
                }
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }]=])
string(FIND "${sdl_hidapi_contents}" "${sdl_hidapi_old}" sdl_hidapi_pump)
if(sdl_hidapi_pump EQUAL -1)
    message(FATAL_ERROR "Review the SDL Windows HIDAPI message pump before updating SDL.")
endif()
string(REPLACE "${sdl_hidapi_old}" "${sdl_hidapi_new}" sdl_hidapi_contents "${sdl_hidapi_contents}")

get_target_property(sdl_hidapi_sources SDL3-static SOURCES)
list(FIND sdl_hidapi_sources "${sdl_hidapi_source}" sdl_hidapi_index)
if(sdl_hidapi_index EQUAL -1)
    message(FATAL_ERROR "SDL's HIDAPI source is missing from the static target.")
endif()
list(REMOVE_ITEM sdl_hidapi_sources "${sdl_hidapi_source}")
set_property(TARGET SDL3-static PROPERTY SOURCES "${sdl_hidapi_sources}")
set(sdl_hidapi_generated "${CMAKE_CURRENT_BINARY_DIR}/sdl_hidapi_bridge.c")
file(CONFIGURE OUTPUT "${sdl_hidapi_generated}" CONTENT "${sdl_hidapi_contents}" @ONLY)
target_sources(SDL3-static PRIVATE "${sdl_hidapi_generated}")
target_include_directories(SDL3-static PRIVATE "${sdl_source_root}/src/hidapi")
