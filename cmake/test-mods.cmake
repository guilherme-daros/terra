# Lays out the mods the tests load: the samples and the hostile ones as folders,
# and one more packed into a zip.
file(REMOVE_RECURSE "${OUTPUT}")
file(COPY "${SOURCE}/mods/" DESTINATION "${OUTPUT}")
file(COPY "${SOURCE}/tests/mods/" DESTINATION "${OUTPUT}")
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E tar cf "${OUTPUT}/zipped.zip" --format=zip mod.lua main.lua extra.lua
  WORKING_DIRECTORY "${SOURCE}/tests/zipmod"
  COMMAND_ERROR_IS_FATAL ANY)
