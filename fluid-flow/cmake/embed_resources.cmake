file(READ ${PNG_FILE} PNG_HEX HEX)
string(REGEX REPLACE "([0-9a-fA-F][0-9a-fA-F])" "0x\\1," PNG_BYTES "${PNG_HEX}")

file(WRITE ${OUTPUT_FILE} "#pragma once\n\n#include <cstddef>\n\n")

file(APPEND ${OUTPUT_FILE}
    "inline constexpr unsigned char kDitheringPng[] = {\n${PNG_BYTES}\n};\n\n"
)
file(APPEND ${OUTPUT_FILE}
    "inline constexpr std::size_t kDitheringPngSize = sizeof(kDitheringPng);\n"
)
