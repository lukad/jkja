# Stability test of the screenshot harness (docs/decisions/0028-screenshot-harness.md):
# takes the pictures of a camera list twice, each time in a new engine process with an
# empty write directory, and requires the two sets to be equal in every pixel.
#
#   cmake -DJASP=<engine executable> -DCOMPARE=<compare-images executable>
#         -DWORK_DIR=<scratch directory> -DMAP=<map name> -DCAMERAS=<camera list>
#         [-DEMULATOR=<command>] -P CameraShotsTest.cmake
#
# Like the render smoke test it needs the retail game data, found through the
# environment variable JKA_GAMEDATA_DIR, and an OpenGL context on SDL's offscreen video
# driver; without either it prints a line starting with SKIPPED, which ctest reports as
# "skipped". Nothing is written to the game data: the engine's write directories are in
# WORK_DIR.

if(NOT DEFINED ENV{JKA_GAMEDATA_DIR} OR "$ENV{JKA_GAMEDATA_DIR}" STREQUAL "")
  message("SKIPPED: JKA_GAMEDATA_DIR is not set")
  return()
endif()
set(gamedata "$ENV{JKA_GAMEDATA_DIR}")
if(NOT IS_DIRECTORY "${gamedata}/base")
  message(FATAL_ERROR "JKA_GAMEDATA_DIR does not name a directory that contains base/")
endif()

# As in the smoke tests: the engine keeps its memory until the process ends, which a leak
# checker reports as leaks; every other finding of the sanitizers ends the run.
set(ENV{ASAN_OPTIONS} "detect_leaks=0:abort_on_error=0")
set(ENV{UBSAN_OPTIONS} "halt_on_error=1:print_stacktrace=1")
set(ENV{SDL_VIDEODRIVER} "offscreen")
set(ENV{SDL_AUDIODRIVER} "dummy")

foreach(run IN ITEMS first second)
  set(home "${WORK_DIR}/${run}")
  file(REMOVE_RECURSE "${home}")
  file(MAKE_DIRECTORY "${home}")

  # The harness quits the engine after its last picture. The size of the pictures is
  # fixed by r_mode 3, 640 by 480.
  execute_process(
    COMMAND ${EMULATOR} "${JASP}"
      +set fs_basepath "${gamedata}"
      +set fs_homepath "${home}"
      +set r_fullscreen 0
      +set r_mode 3
      +camerashots "${CAMERAS}"
      +map "${MAP}"
    WORKING_DIRECTORY "${WORK_DIR}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE output
    TIMEOUT 600
  )

  # The engine names GLimp_Init in the error with which it gives up on the window.
  if(NOT result EQUAL 0 AND output MATCHES "GLimp_Init\\(\\) - ")
    message("SKIPPED: no offscreen OpenGL context on this machine\n${output}")
    return()
  endif()
  message("${output}")

  if(NOT result EQUAL 0)
    message(FATAL_ERROR "the ${run} run of the engine ended with status ${result}")
  endif()
  if(NOT output MATCHES "camerashots: [0-9]+ pictures in ")
    message(FATAL_ERROR "the ${run} run ended without taking its pictures")
  endif()
endforeach()

execute_process(
  COMMAND ${EMULATOR} "${COMPARE}" --max-delta-e 0 --max-share 0
    "${WORK_DIR}/first/base/camerashots/legacy/${MAP}"
    "${WORK_DIR}/second/base/camerashots/legacy/${MAP}"
  RESULT_VARIABLE result
)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "the pictures of the two runs differ (compare-images status ${result})")
endif()
