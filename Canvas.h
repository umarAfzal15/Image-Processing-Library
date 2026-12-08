#ifndef CANVAS_H
#define CANVAS_H
#include "Pixel.h"
#include "Kernel.h"
class Canvas {
private:
    int width;
    int height;
    Pixel* data; // Contiguous 1D heap array representing the 2D grid
    // You may add private helper functions and members here.
    Canvas& operator=(const Canvas&); // declared, never defined: use copyFrom
public:
// Lifecycle Management
    Canvas(int w, int h);
    ~Canvas();
    Canvas(const Canvas& other);
    void copyFrom(const Canvas& other); // Deep copy replacement for assignment
    // Coordinate Access
    Pixel& at(int x, int y);
    const Pixel& at(int x, int y) const;
    // Raw Buffer Ingestion
    void loadFromRaw(const void* sourceBytes, int srcWidth, int srcHeight,
    int sourceRowStrideBytes);
    // Color Adjustments
    // Uniform scaling
    Canvas scaleBrightness(float factor) const;
    // Per-channel scaling
    Canvas scaleBrightness(float rFactor, float gFactor, float bFactor) const;
    Canvas invertColors() const;
    // Composition
    Canvas stitchHorizontal(const Canvas& rightSide) const;
    Canvas stackVertical(const Canvas& bottomSide) const;
    // Sub-canvas Operations
    Canvas crop(int x, int y, int cropWidth, int cropHeight) const;
    // Overwrite
    void paste(const Canvas& source, int destX, int destY);
    // Skip key-colored pixels
    void paste(const Canvas& source, int destX, int destY,
    const Pixel& transparentKey);
    // Geometric Transformations
    Canvas flipHorizontal() const;
    Canvas flipVertical() const;
    Canvas rotate90Clockwise() const;
    // Spatial Filtering
    Canvas applyFilter(const Kernel& kernel) const;
    Canvas applyFilter(const float* weights, int kernelSize) const;
    // Accessors
    int getWidth() const;
    int getHeight() const;
    const Pixel* getRawData() const;
};

inline Canvas::Canvas(int w, int h) {
    if (w <= 0 || h <= 0) {
        width = 0;
        height = 0;
        data = nullptr;
    }
    else {
        width = w;
        height = h;
        data = new Pixel[width * height];
        for (int i = 0; i < width * height; ++i) {
            data[i].r = 0;
            data[i].g = 0;
            data[i].b = 0;
        }
    }
}

inline Canvas::~Canvas() {
    delete[] data;
    data = nullptr;
    width = 0;
    height = 0;
}

inline Canvas::Canvas(const Canvas& other) {
    if (other.width <= 0 || other.height <= 0 || other.data == nullptr) {
        width = 0;
        height = 0;
        data = nullptr;
    } else {
        width = other.width;
        height = other.height;
        data = new Pixel[width * height];
        for (int i = 0; i < width * height; ++i) {
            data[i] = other.data[i];
        }
    }
}

inline void Canvas::copyFrom(const Canvas& other) {
    if (this == &other) {
        return;
    }

    delete[] data;
    data = nullptr;
    width = 0;
    height = 0;

    if (other.width <= 0 || other.height <= 0 || other.data == nullptr) {
        return;
    }

    width = other.width;
    height = other.height;
    data = new Pixel[width * height];

    for (int i = 0; i < width * height; ++i) {
        data[i] = other.data[i];
    }
}

inline Pixel& Canvas::at(int x, int y) {
    return data[y * width + x];
}

inline const Pixel& Canvas::at(int x, int y) const {
    return data[y * width + x];
}

inline void Canvas::loadFromRaw(const void* sourceBytes, int srcWidth, int srcHeight, int sourceRowStrideBytes) {
    delete[] data;
    data = nullptr;
    width = 0;
    height = 0;

    if (sourceBytes == nullptr || srcWidth <= 0 || srcHeight <= 0) {
        return;
    }

    width = srcWidth;
    height = srcHeight;
    data = new Pixel[width * height];

    const uint8_t* bytePtr = static_cast<const uint8_t*>(sourceBytes);

    for (int y = 0; y < height; ++y) {
        const uint8_t* rowStart = bytePtr + (y * sourceRowStrideBytes);
        for (int x = 0; x < width; ++x) {
            Pixel& p = this->at(x, y);
            p.r = rowStart[x * 3 + 0];
            p.g = rowStart[x * 3 + 1];
            p.b = rowStart[x * 3 + 2];
        }
    }
}

inline Canvas Canvas::scaleBrightness(float factor) const {
    Canvas result(width, height);
    if (width <= 0 || height <= 0 || data == nullptr) {
        return result;
    }

    if (factor < 0.0f) {
        factor = 0.0f;
    }

    for (int i = 0; i < width * height; ++i) {
        // for Red
        float valR = data[i].r * factor;
        if (valR > 255.0f) {
            valR = 255.0f;
        }
        int r = static_cast<int>(valR + 0.5f);
        if (r > 255) {
            r = 255;
        }
        if (r < 0) {
            r = 0;
        }
        result.data[i].r = static_cast<uint8_t>(r);

        // for Green
        float valG = data[i].g * factor;
        if (valG > 255.0f) {
            valG = 255.0f;
        }
        int g = static_cast<int>(valG + 0.5f);
        if (g > 255) {
            g = 255;
        }
        if (g < 0) {
            g = 0;
        }
        result.data[i].g = static_cast<uint8_t>(g);

        // for Blue
        float valB = data[i].b * factor;
        if (valB > 255.0f) {
            valB = 255.0f;
        }
        int b = static_cast<int>(valB + 0.5f);
        if (b > 255) {
            b = 255;
        }
        if (b < 0) {
            b = 0;
        }
        result.data[i].b = static_cast<uint8_t>(b);
    }

    return result;
}

inline Canvas Canvas::scaleBrightness(float rFactor, float gFactor, float bFactor) const {
    Canvas result(width, height);

    if (width <= 0 || height <= 0 || data == nullptr) {
        return result;
    }

    if (rFactor < 0.0f) {
        rFactor = 0.0f;
    }
    if (gFactor < 0.0f) {
        gFactor = 0.0f;
    }
    if (bFactor < 0.0f) {
        bFactor = 0.0f;
    }

    for (int i = 0; i < width * height; ++i) {
        // for Red
        float valR = data[i].r * rFactor;
        if (valR > 255.0f) {
            valR = 255.0f;
        }
        int r = static_cast<int>(valR + 0.5f);
        if (r > 255) {
            r = 255;
        }
        if (r < 0) {
            r = 0;
        }
        result.data[i].r = static_cast<uint8_t>(r);

        // for Green
        float valG = data[i].g * gFactor;
        if (valG > 255.0f) {
            valG = 255.0f;
        }
        int g = static_cast<int>(valG + 0.5f);
        if (g > 255) {
            g = 255;
        }
        if (g < 0) {
            g = 0;
        }
        result.data[i].g = static_cast<uint8_t>(g);

        // for Blue
        float valB = data[i].b * bFactor;
        if (valB > 255.0f) {
            valB = 255.0f;
        }
        int b = static_cast<int>(valB + 0.5f);
        if (b > 255) {
            b = 255;
        }
        if (b < 0) {
            b = 0;
        }
        result.data[i].b = static_cast<uint8_t>(b);
    }

    return result;
}

inline Canvas Canvas::invertColors() const {
    Canvas result(width, height);

    if (width <= 0 || height <= 0 || data == nullptr) {
        return result;
    }

    for (int i = 0; i < width * height; ++i) {

        uint8_t invertR = 255 - data[i].r;
        result.data[i].r = invertR;

        uint8_t invertG = 255 - data[i].g;
        result.data[i].g = invertG;

        uint8_t invertB = 255 - data[i].b;
        result.data[i].b = invertB;
    }

    return result;
}

inline Canvas Canvas::stitchHorizontal(const Canvas& rightSide) const {
    bool leftEmpty = (width <= 0 || height <= 0 || data == nullptr);
    bool rightEmpty = (rightSide.width <= 0 || rightSide.height <= 0 || rightSide.data == nullptr);

    if (leftEmpty && rightEmpty) {
        return Canvas(0, 0);
    }
    if (leftEmpty) {
        return rightSide;
    }
    if (rightEmpty) {
        return *this;
    }

    int newWidth = this->width + rightSide.width;
    int newHeight = (this->height > rightSide.height) ? this->height : rightSide.height;

    Canvas result(newWidth, newHeight);

    //Copy left side (*this)
    for (int y = 0; y < this->height; ++y) {
        for (int x = 0; x < this->width; ++x) {
            result.at(x, y) = this->at(x, y);
        }
    }

    // Copy right side (rightSide)
    for (int y = 0; y < rightSide.height; ++y) {
        for (int x = 0; x < rightSide.width; ++x) {
            result.at(this->width + x, y) = rightSide.at(x, y);
        }
    }

    return result;
}

inline Canvas Canvas::stackVertical(const Canvas& bottomSide) const {
    bool upEmpty = (width <= 0 || height <= 0 || data == nullptr);
    bool downEmpty = (bottomSide.width <= 0 || bottomSide.height <= 0 || bottomSide.data == nullptr);

    if (upEmpty && downEmpty) {
        return Canvas(0, 0);
    }
    if (upEmpty) {
        return bottomSide;
    }
    if (downEmpty) {
        return *this;
    }

    int newHeight = this->height + bottomSide.height;
    int newWidth = (this->width > bottomSide.width) ? this->width : bottomSide.width;

    Canvas result(newWidth, newHeight);

    // Copy top side (*this)
    for (int y = 0; y < this->height; ++y) {
        for (int x = 0; x < this->width; ++x) {
            result.at(x, y) = this->at(x, y);
        }
    }

    //Copy bottom side (bottomSide) directly below *this
    for (int y = 0; y < bottomSide.height; ++y) {
        for (int x = 0; x < bottomSide.width; ++x) {
            result.at(x, this->height + y) = bottomSide.at(x, y);
        }
    }

    return result;
}

inline Canvas Canvas::crop(int x, int y, int cropWidth, int cropHeight) const {
    if (cropWidth <= 0 || cropHeight <= 0 || data == nullptr) {
        return Canvas(0, 0);
    }

    Canvas result(cropWidth, cropHeight);

    for (int i = 0; i < cropHeight; ++i) {
        for (int j = 0; j < cropWidth; ++j) {
            result.at(j, i) = this->at(x + j, y + i);
        }
    }

    return result;
}

inline void Canvas::paste(const Canvas& source, int destX, int destY) {
    if (source.width <= 0 || source.height <= 0 || source.data == nullptr ||
        width <= 0 || height <= 0 || data == nullptr) {
        return;
    }

    for (int y = 0; y < source.height; ++y) {
        int targetY = destY + y;
        if (targetY < 0 || targetY >= this->height) {
            continue; // Skip lines that fall outside vertically
        }

        for (int x = 0; x < source.width; ++x) {
            int targetX = destX + x;
            if (targetX < 0 || targetX >= this->width) {
                continue; // Skip pixels that fall outside horizontally
            }

            this->at(targetX, targetY) = source.at(x, y);
        }
    }
}

inline void Canvas::paste(const Canvas& source, int destX, int destY, const Pixel& transparentKey) {
    if (source.width <= 0 || source.height <= 0 || source.data == nullptr ||
        width <= 0 || height <= 0 || data == nullptr) {
        return;
    }

    for (int y = 0; y < source.height; ++y) {
        int targetY = destY + y;
        if (targetY < 0 || targetY >= this->height) {
            continue; // Skip rows outside canvas boundaries
        }

        for (int x = 0; x < source.width; ++x) {
            int targetX = destX + x;
            if (targetX < 0 || targetX >= this->width) {
                continue; // Skip columns outside canvas boundaries
            }

            const Pixel& srcPix = source.at(x, y);

            // Skip pixel if it matches the transparent key on all 3 channels
            if (srcPix.r == transparentKey.r &&
                srcPix.g == transparentKey.g &&
                srcPix.b == transparentKey.b) {
                continue;
            }

            this->at(targetX, targetY) = srcPix;
        }
    }
}

inline Canvas Canvas::flipHorizontal() const {
    if (width <= 0 || height <= 0 || data == nullptr) {
        return Canvas(0, 0);
    }

    Canvas result(width, height);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            result.at(width - 1 - x, y) = this->at(x, y);
        }
    }

    return result;
}

inline Canvas Canvas::flipVertical() const {
    if (width <= 0 || height <= 0 || data == nullptr) {
        return Canvas(0, 0);
    }

    Canvas result(width, height);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            result.at(x, height - 1 - y) = this->at(x, y);
        }
    }

    return result;
}

inline Canvas Canvas::rotate90Clockwise() const {
    if (width <= 0 || height <= 0 || data == nullptr) {
        return Canvas(0, 0);
    }

    // Dimensions swap, width becomes height, height becomes width
    Canvas result(height, width);

    for (int newY = 0; newY < result.height; ++newY) {
        for (int newX = 0; newX < result.width; ++newX) {
            // According to formula: new pixel (x, y) is old pixel (y, h - 1 - x)
            result.at(newX, newY) = this->at(newY, this->height - 1 - newX);
        }
    }

    return result;
}

inline Canvas Canvas::applyFilter(const Kernel& kernel) const {
    return applyFilter(kernel.weights, kernel.size);
}

inline Canvas Canvas::applyFilter(const float* weights, int kernelSize) const {

    if (width <= 0 || height <= 0 || data == nullptr || weights == nullptr || kernelSize < 1 || (kernelSize % 2 == 0)) { 
        return Canvas(0, 0); //
    }

    Canvas result(width, height); 
    int r = kernelSize / 2; // Radius to center the kernel window

    for (int y = 0; y < height; ++y) { 
        for (int x = 0; x < width; ++x) { 
            float sumR = 0.0f;
            float sumG = 0.0f; 
            float sumB = 0.0f; 

            for (int i = 0; i < kernelSize; ++i) { 
                for (int j = 0; j < kernelSize; ++j) { 

                    // Calculate horizontal coordinate and clamp inline to
                    int cx = x + j - r; 
                    if (cx < 0) cx = 0; 
                    if (cx >= width) cx = width - 1;

                    // Calculate vertical coordinate and clamp inline to [0, height - 1]
                    int cy = y + i - r;
                    if (cy < 0) cy = 0; 
                    if (cy >= height) cy = height - 1; 

                    const Pixel& p = this->at(cx, cy); 
                    float w = weights[i * kernelSize + j];

                    sumR += p.r * w; 
                    sumG += p.g * w; 
                    sumB += p.b * w; 
                }
            }

            // Clamping Red channel directly inline
            if (sumR < 0.0f) { 
                result.at(x, y).r = 0;
            }
            else if (sumR > 255.0f) { 
                result.at(x, y).r = 255; 
            }
            else {
                result.at(x, y).r = static_cast<uint8_t>(sumR + 0.5f);
            }

            // Clamping Green channel directly inline
            if (sumG < 0.0f) { 
                result.at(x, y).g = 0; 
            }
            else if (sumG > 255.0f) {
                result.at(x, y).g = 255; 
            }
            else {
                result.at(x, y).g = static_cast<uint8_t>(sumG + 0.5f);
            }

            // Clamping Blue channel directly inline
            if (sumB < 0.0f) {
                result.at(x, y).b = 0; 
            }
            else if (sumB > 255.0f) { 
                result.at(x, y).b = 255;
            }
            else {
                result.at(x, y).b = static_cast<uint8_t>(sumB + 0.5f); 
            }
        }
    }

    return result;
}

inline int Canvas::getWidth() const {
    return width;
}

inline int Canvas::getHeight() const {
    return height;
}

inline const Pixel* Canvas::getRawData() const {
    return data;
}

#endif // CANVAS_H