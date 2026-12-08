#include <iostream>
#include <string>

// Suppress third-party warnings from STB headers
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#endif

// Expand STB implementation once, then immediately undefine macros
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#undef STB_IMAGE_IMPLEMENTATION

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#undef STB_IMAGE_WRITE_IMPLEMENTATION

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

// Project Headers
#include "Pixel.h"
#include "Kernel.h"
#include "Canvas.h"
#include "BmpCodec.h"
#include "ImageProcessing.h"

int main() {
    ImageProcessing engine;

    const std::string imgPathA = "photo.png";
    const std::string imgPathB = "my_photo.png";

    const std::string bmpPathA = "photo_converted.bmp";
    const std::string bmpPathB = "my_photo_converted.bmp";

    std::cout << "====================================================\n";
    std::cout << "    DUAL PHOTO FULL ENGINE VISUAL VERIFICATION      \n";
    std::cout << "====================================================\n\n";

    // -----------------------------------------------------------------
    // 1. Ingestion: Transcode both PNGs to 24-bit BMPs
    // -----------------------------------------------------------------
    std::cout << ">>> 1. Transcoding " << imgPathA << " to " << bmpPathA << "...\n";
    if (!engine.TranscodeToBMP(imgPathA, bmpPathA)) {
        std::cerr << ">>> [ERROR] Failed to load " << imgPathA
            << ". Make sure the file exists in this directory.\n";
        return 1;
    }
    std::cout << "[SUCCESS] Created " << bmpPathA << " on disk.\n";

    std::cout << ">>> 2. Transcoding " << imgPathB << " to " << bmpPathB << "...\n";
    if (!engine.TranscodeToBMP(imgPathB, bmpPathB)) {
        std::cerr << ">>> [ERROR] Failed to load " << imgPathB
            << ". Make sure the file exists in this directory.\n";
        return 1;
    }
    std::cout << "[SUCCESS] Created " << bmpPathB << " on disk.\n\n";

    // -----------------------------------------------------------------
    // 2. Single Image Processing (Brightness & Inversion)
    // -----------------------------------------------------------------
    std::cout << ">>> 3. Testing ProcessSingleImage (Uniform 1.5x Brightness)...\n";
    if (engine.ProcessSingleImage(bmpPathA, "out_bright.png", 1.5f, false)) {
        std::cout << "[SUCCESS] Created 'out_bright.png'.\n";
    }

    std::cout << ">>> 4. Testing ProcessSingleImage (Photographic Negative)...\n";
    if (engine.ProcessSingleImage(bmpPathA, "out_inverted.png", 1.0f, true)) {
        std::cout << "[SUCCESS] Created 'out_inverted.png'.\n";
    }

    std::cout << ">>> 5. Testing ProcessSingleImage (Per-Channel Color Tint)...\n";
    // Scale Red by 1.8x, Green by 1.0x, Blue by 0.3x
    if (engine.ProcessSingleImage(bmpPathA, "out_tint.png", 1.8f, 1.0f, 0.3f, false)) {
        std::cout << "[SUCCESS] Created 'out_tint.png'.\n\n";
    }

    // -----------------------------------------------------------------
    // 3. Composition: Stitching photo.png and my_photo.png
    // -----------------------------------------------------------------
    std::cout << ">>> 6. Testing StitchImages (Horizontal Side-by-Side)...\n";
    if (engine.StitchImages(bmpPathA, bmpPathB, "out_stitch_horizontal.png", true)) {
        std::cout << "[SUCCESS] Created 'out_stitch_horizontal.png'.\n";
    }

    std::cout << ">>> 7. Testing StitchImages (Vertical Stack)...\n";
    if (engine.StitchImages(bmpPathA, bmpPathB, "out_stitch_vertical.png", false)) {
        std::cout << "[SUCCESS] Created 'out_stitch_vertical.png'.\n\n";
    }

    // -----------------------------------------------------------------
    // 4. Sub-Canvas Operations: Crop & Paste
    // -----------------------------------------------------------------
    std::cout << ">>> 8. Testing CropAndSave (Crop 200x200 patch from photo)...\n";
    if (engine.CropAndSave(bmpPathA, "out_cropped.png", 50, 50, 200, 200)) {
        std::cout << "[SUCCESS] Created 'out_cropped.png'.\n";
    }

    std::cout << ">>> 9. Testing PasteImage (Opaque Stamp of my_photo onto photo)...\n";
    if (engine.PasteImage(bmpPathA, bmpPathB, "out_pasted_opaque.png", 50, 50)) {
        std::cout << "[SUCCESS] Created 'out_pasted_opaque.png'.\n";
    }

    std::cout << ">>> 10. Testing PasteImage (Chroma-Key Skipping Black (0,0,0))...\n";
    if (engine.PasteImage(bmpPathA, bmpPathB, "out_pasted_key.png", 50, 50, 0, 0, 0)) {
        std::cout << "[SUCCESS] Created 'out_pasted_key.png'.\n\n";
    }

    // -----------------------------------------------------------------
    // 5. Geometry Transformations
    // -----------------------------------------------------------------
    std::cout << ">>> 11. Testing TransformGeometry (0 = Horizontal Flip)...\n";
    if (engine.TransformGeometry(bmpPathA, "out_flip_h.png", 0)) {
        std::cout << "[SUCCESS] Created 'out_flip_h.png'.\n";
    }

    std::cout << ">>> 12. Testing TransformGeometry (1 = Vertical Flip)...\n";
    if (engine.TransformGeometry(bmpPathA, "out_flip_v.png", 1)) {
        std::cout << "[SUCCESS] Created 'out_flip_v.png'.\n";
    }

    std::cout << ">>> 13. Testing TransformGeometry (2 = Rotate 90 CW)...\n";
    if (engine.TransformGeometry(bmpPathA, "out_rotate90.png", 2)) {
        std::cout << "[SUCCESS] Created 'out_rotate90.png'.\n\n";
    }

    // -----------------------------------------------------------------
    // 6. Convolution Filtering (Blur, Sharpen, Edge Detect)
    // -----------------------------------------------------------------
    std::cout << ">>> 14. Testing ApplyConvolution (3x3 Box Blur)...\n";
    const float w3 = 1.0f / 9.0f;
    float blurWeights[9] = {
        w3, w3, w3,
        w3, w3, w3,
        w3, w3, w3
    };
    if (engine.ApplyConvolution(bmpPathA, "out_convolution_blur.png", blurWeights, 3)) {
        std::cout << "[SUCCESS] Created 'out_convolution_blur.png'.\n";
    }

    std::cout << ">>> 15. Testing ApplyConvolution (3x3 Sharpen)...\n";
    float sharpenWeights[9] = {
         0.0f, -1.0f,  0.0f,
        -1.0f,  5.0f, -1.0f,
         0.0f, -1.0f,  0.0f
    };
    if (engine.ApplyConvolution(bmpPathA, "out_convolution_sharpen.png", sharpenWeights, 3)) {
        std::cout << "[SUCCESS] Created 'out_convolution_sharpen.png'.\n";
    }

    std::cout << ">>> 16. Testing ApplyConvolution (3x3 Edge Detection)...\n";
    float edgeWeights[9] = {
        -1.0f, -1.0f, -1.0f,
        -1.0f,  8.0f, -1.0f,
        -1.0f, -1.0f, -1.0f
    };
    if (engine.ApplyConvolution(bmpPathA, "out_convolution_edge.png", edgeWeights, 3)) {
        std::cout << "[SUCCESS] Created 'out_convolution_edge.png'.\n\n";
    }

    std::cout << "====================================================\n";
    std::cout << "All visual operations completed successfully!\n";
    std::cout << "Open your folder in File Explorer to inspect the generated images.\n";
    std::cout << "====================================================\n";

    return 0;
}