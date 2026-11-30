# Self-test of make-icon.
#
#   cmake -DMAKE_ICON=<exe> -DSVG=<icon.svg> -DWORK_DIR=<dir> [-DEMULATOR=<command>]
#         -P make_icon_selftest.cmake
#
# Makes the icons from the project's SVG and checks what Windows, macOS and the Linux
# icon theme read from them: the structure of the ICO and ICNS files, and the size of
# every PNG image in them and beside them.

foreach(required IN ITEMS MAKE_ICON SVG WORK_DIR)
  if(NOT ${required})
    message(FATAL_ERROR "${required} is not set")
  endif()
endforeach()

file(REMOVE_RECURSE "${WORK_DIR}")
execute_process(
  COMMAND ${EMULATOR} "${MAKE_ICON}" "${SVG}" "${WORK_DIR}"
  RESULT_VARIABLE result
  OUTPUT_VARIABLE output
  ERROR_VARIABLE output
)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "make-icon failed (${result}):\n${output}")
endif()

# The unsigned number in `count` bytes at `offset`, in either byte order.
function(read_number file offset count order out)
  file(READ "${file}" hex OFFSET ${offset} LIMIT ${count} HEX)
  string(LENGTH "${hex}" length)
  math(EXPR wanted "${count} * 2")
  if(NOT length EQUAL wanted)
    message(FATAL_ERROR "${file} ends before byte ${offset} + ${count}")
  endif()
  if(order STREQUAL "little")
    set(swapped "")
    math(EXPR last "${count} - 1")
    foreach(i RANGE ${last})
      math(EXPR at "(${last} - ${i}) * 2")
      string(SUBSTRING "${hex}" ${at} 2 byte)
      string(APPEND swapped "${byte}")
    endforeach()
    set(hex "${swapped}")
  endif()
  math(EXPR value "0x${hex}" OUTPUT_FORMAT DECIMAL)
  set(${out} ${value} PARENT_SCOPE)
endfunction()

# Fails unless a PNG image of `size` pixels square starts at `offset`.
function(expect_png file offset size what)
  file(READ "${file}" signature OFFSET ${offset} LIMIT 8 HEX)
  if(NOT signature STREQUAL "89504e470d0a1a0a")
    message(FATAL_ERROR "${what}: no PNG image")
  endif()
  math(EXPR width_at "${offset} + 16")
  math(EXPR height_at "${offset} + 20")
  read_number("${file}" ${width_at} 4 big width)
  read_number("${file}" ${height_at} 4 big height)
  if(NOT width EQUAL size OR NOT height EQUAL size)
    message(FATAL_ERROR "${what}: ${width} by ${height} pixels, not ${size}")
  endif()
endfunction()

# Linux icon theme
foreach(size IN ITEMS 16 22 24 32 48 64 128 256 512)
  expect_png("${WORK_DIR}/png/${size}.png" 0 ${size} "png/${size}.png")
endforeach()

# Windows: an icon directory, 16 bytes per image, then the images.
set(ico "${WORK_DIR}/jasp.ico")
file(SIZE "${ico}" ico_size)
read_number("${ico}" 0 2 little reserved)
read_number("${ico}" 2 2 little type)
read_number("${ico}" 4 2 little count)
if(NOT reserved EQUAL 0 OR NOT type EQUAL 1 OR NOT count EQUAL 6)
  message(FATAL_ERROR "jasp.ico: header ${reserved} ${type} ${count}, not 0 1 6")
endif()
set(end 0)
set(entry 6)
foreach(size IN ITEMS 16 24 32 48 64 256)
  read_number("${ico}" ${entry} 1 little width)
  math(EXPR bytes_at "${entry} + 8")
  math(EXPR offset_at "${entry} + 12")
  read_number("${ico}" ${bytes_at} 4 little bytes)
  read_number("${ico}" ${offset_at} 4 little offset)
  if(NOT (width EQUAL size OR (size EQUAL 256 AND width EQUAL 0)))
    message(FATAL_ERROR "jasp.ico: entry for ${size} pixels says ${width}")
  endif()
  expect_png("${ico}" ${offset} ${size} "jasp.ico, ${size} pixels")
  math(EXPR end "${offset} + ${bytes}")
  math(EXPR entry "${entry} + 16")
endforeach()
if(NOT end EQUAL ico_size)
  message(FATAL_ERROR "jasp.ico: the last image ends at ${end}, the file at ${ico_size}")
endif()

# macOS: "icns", the length of the file, then type, length and data of each image.
set(icns "${WORK_DIR}/jasp.icns")
file(SIZE "${icns}" icns_size)
file(READ "${icns}" magic LIMIT 4 HEX)
read_number("${icns}" 4 4 big length)
string(HEX "icns" icns_magic)
if(NOT magic STREQUAL icns_magic OR NOT length EQUAL icns_size)
  message(FATAL_ERROR "jasp.icns: header ${magic} ${length}, file ${icns_size}")
endif()
set(at 8)
foreach(entry IN ITEMS icp4:16 icp5:32 icp6:64 ic07:128 ic08:256 ic09:512 ic10:1024)
  string(REPLACE ":" ";" entry "${entry}")
  list(GET entry 0 expected_type)
  list(GET entry 1 size)
  file(READ "${icns}" type OFFSET ${at} LIMIT 4 HEX)
  string(HEX "${expected_type}" expected_hex)
  math(EXPR length_at "${at} + 4")
  read_number("${icns}" ${length_at} 4 big length)
  if(NOT type STREQUAL expected_hex)
    message(FATAL_ERROR "jasp.icns: type ${type} at ${at}, not ${expected_type}")
  endif()
  math(EXPR data_at "${at} + 8")
  expect_png("${icns}" ${data_at} ${size} "jasp.icns, ${expected_type}")
  math(EXPR at "${at} + ${length}")
endforeach()
if(NOT at EQUAL icns_size)
  message(FATAL_ERROR "jasp.icns: the last image ends at ${at}, the file at ${icns_size}")
endif()

# The window's icon
file(READ "${WORK_DIR}/jasp_icon.cpp" source)
if(NOT source MATCHES "sysIconSize = 256;" OR NOT source MATCHES "sysIconPixels\\[\\]")
  message(FATAL_ERROR "jasp_icon.cpp does not define the window's icon")
endif()

message(STATUS "make-icon self-test passed")
