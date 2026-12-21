file(READ ${PNG_FILE} PNG_HEX HEX)
string(REGEX REPLACE "([0-9a-fA-F][0-9a-fA-F])" "0x\\1," PNG_BYTES "${PNG_HEX}")
file(READ ${JSON_FILE} JSON_HEX HEX)
string(REGEX REPLACE "([0-9a-fA-F][0-9a-fA-F])" "0x\\1," JSON_BYTES "${JSON_HEX}")

file(WRITE ${OUTPUT_FILE} "#pragma once\n\n#include <cstddef>\n\n")

file(APPEND ${OUTPUT_FILE}
    "inline constexpr unsigned char kGlyphAtlasPng[] = {\n${PNG_BYTES}\n};\n\n"
)
file(APPEND ${OUTPUT_FILE}
    "inline constexpr std::size_t kGlyphAtlasPngSize = sizeof(kGlyphAtlasPng);\n\n"
)
file(APPEND ${OUTPUT_FILE}
    "inline constexpr unsigned char kGlyphAtlasJson[] = {\n${JSON_BYTES}\n};\n\n"
)
file(APPEND ${OUTPUT_FILE}
    "inline constexpr std::size_t kGlyphAtlasJsonSize = sizeof(kGlyphAtlasJson);\n"
)
