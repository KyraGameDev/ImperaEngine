MESSAGE(STATUS "Fetching TGUI 1.17.0")

SET(TGUI_BACKEND "SDL_RENDERER" CACHE STRING "" FORCE)

FetchContent_Declare(
  tgui
  GIT_REPOSITORY https://github.com/texus/TGUI.git
  GIT_TAG        v1.13.0
)

FetchContent_MakeAvailable(tgui)