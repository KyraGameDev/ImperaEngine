MESSAGE(STATUS "Fetching SDL_TTF 3.2.2")

SET(SDLTTF_VENDORED ON CACHE BOOL "" FORCE)

FetchContent_Declare(
  sdl_ttf
  GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
  GIT_TAG        release-3.2.2
)

FetchContent_MakeAvailable(sdl_ttf)