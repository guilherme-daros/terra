# Regenerates the Lua type definitions and compares them with mods/defs.
file(REMOVE_RECURSE "${OUTPUT}")
file(MAKE_DIRECTORY "${OUTPUT}")
execute_process(COMMAND "${TERRA}" --emit-defs "${OUTPUT}" COMMAND_ERROR_IS_FATAL ANY)
file(GLOB generated RELATIVE "${OUTPUT}" "${OUTPUT}/*.lua")
foreach(name IN LISTS generated)
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E compare_files --ignore-eol "${OUTPUT}/${name}" "${SOURCE}/mods/defs/${name}"
    RESULT_VARIABLE different)
  if(different)
    message(SEND_ERROR "mods/defs/${name} is out of date: run `terra --emit-defs mods/defs`")
  endif()
endforeach()
