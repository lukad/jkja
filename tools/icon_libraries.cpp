// The implementations of the single-header libraries make-icon uses. They are third-party
// code, compiled apart from the tool and without its warnings.

#define NANOSVG_IMPLEMENTATION
#include "../external/nanosvg/nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "../external/nanosvg/nanosvgrast.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO
#include "../external/stb/stb_image_write.h"
