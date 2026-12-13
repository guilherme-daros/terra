# terra_embed(target symbol file)
function(terra_embed target symbol input)
  set(output "${CMAKE_CURRENT_BINARY_DIR}/embedded/${symbol}.h")
  add_custom_command(
    OUTPUT "${output}"
    COMMAND "${CMAKE_COMMAND}" "-DINPUT=${input}" "-DOUTPUT=${output}" "-DNAME=${symbol}" -P
            "${CMAKE_CURRENT_SOURCE_DIR}/cmake/bin2c.cmake"
    DEPENDS "${input}" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/bin2c.cmake"
    VERBATIM)
  target_sources(${target} PRIVATE "${output}")
  target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/embedded")
endfunction()
