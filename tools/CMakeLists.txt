# Repository tools (docs/decisions/0011-repository-tooling-in-cpp.md).

add_executable(check-repo check_repo.cpp repo_text.h)
jasp_strict_warnings(check-repo)

add_executable(fix-includes fix_includes.cpp repo_text.h)
jasp_strict_warnings(fix-includes)

if(BUILD_TESTING)
  # The rules every commit has to keep, applied to this repository.
  add_test(
    NAME check-repo
    COMMAND "${CMAKE_COMMAND}"
      "-DTOOL=$<TARGET_FILE:check-repo>"
      "-DEMULATOR=${CMAKE_CROSSCOMPILING_EMULATOR}"
      "-DTOOL_ARGS=--known-missing=tools/known-missing-includes.txt"
      -P "${PROJECT_SOURCE_DIR}/cmake/RunOnTrackedFiles.cmake"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
  )

  # The tools themselves, applied to small trees with known defects.
  add_test(
    NAME tools-selftest
    COMMAND "${CMAKE_COMMAND}"
      "-DCHECK_REPO=$<TARGET_FILE:check-repo>"
      "-DFIX_INCLUDES=$<TARGET_FILE:fix-includes>"
      "-DEMULATOR=${CMAKE_CROSSCOMPILING_EMULATOR}"
      "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/selftest"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/selftest.cmake"
  )
endif()

# The comparison of the harness's pictures (docs/decisions/0028-screenshot-harness.md).
add_executable(compare-images compare_images.cpp)
jasp_strict_warnings(compare-images)

if(BUILD_TESTING)
  add_test(
    NAME compare-images-selftest
    COMMAND ${CMAKE_CROSSCOMPILING_EMULATOR} $<TARGET_FILE:compare-images>
      --self-test "${CMAKE_CURRENT_BINARY_DIR}/compare-images-selftest"
  )
endif()

# The icon of every platform from the project's SVG (docs/decisions/0026-project-icon.md).
# The libraries it uses are third-party code and are built without the strict warnings.
add_library(jasp-icon-libraries STATIC icon_libraries.cpp)
add_executable(make-icon make_icon.cpp)
target_link_libraries(make-icon PRIVATE jasp-icon-libraries)
jasp_strict_warnings(make-icon)

if(BUILD_TESTING)
  add_test(
    NAME make-icon-selftest
    COMMAND "${CMAKE_COMMAND}"
      "-DMAKE_ICON=$<TARGET_FILE:make-icon>"
      "-DEMULATOR=${CMAKE_CROSSCOMPILING_EMULATOR}"
      "-DSVG=${PROJECT_SOURCE_DIR}/packaging/jasp.svg"
      "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/make-icon-selftest"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/make_icon_selftest.cmake"
  )
endif()
