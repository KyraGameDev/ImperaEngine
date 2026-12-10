MESSAGE(STATUS "Fetching Sol 3.5.0")

FetchContent_Declare(
  sol
  GIT_REPOSITORY https://github.com/ThePhD/sol2.git
  GIT_TAG        v3.5.0
)

FetchContent_MakeAvailable(sol)