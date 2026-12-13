# cmake -DINPUT=file -DOUTPUT=header -DNAME=symbol -P bin2c.cmake
# Turns a file into a C array, so assets can live inside the executable.
file(READ "${INPUT}" hex HEX)
string(LENGTH "${hex}" length)
math(EXPR size "${length} / 2")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${hex}")
file(WRITE "${OUTPUT}" "#pragma once\ninline constexpr unsigned char ${NAME}[] = {${bytes}0x00};\ninline constexpr int ${NAME}_size = ${size};\n")
