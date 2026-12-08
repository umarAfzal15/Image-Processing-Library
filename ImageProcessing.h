#ifndef IMAGE_PROCESSING_H
#define IMAGE_PROCESSING_H
#include "Canvas.h"
#include <string>
#include <cstdint>
#include "stb_image.h"
#include "stb_image_write.h"
#include "BmpCodec.h"
class ImageProcessing {
public:
	// 1. Ingestion & Transcoding to BMP:
	// Loads a PNG or JPG file and writes it out as a 24-bit uncompressed BMP file.
	bool TranscodeToBMP(const std::string& inputPngJpgPath,
		const std::string& outputBmpPath);
	// 2. Basic Processing Pipeline (overloaded):
	// Loads a BMP file, applies brightness scaling and/or color inversion,and saves as a PNG.
	bool ProcessSingleImage(const std::string& inputBmpPath,
		const std::string& outputPngPath,
		float brightnessFactor,
		bool invertColors);
	// Same pipeline, but with independent red/green/blue brightness factors.
	bool ProcessSingleImage(const std::string& inputBmpPath,
		const std::string& outputPngPath,
		float rFactor, float gFactor, float bFactor,
		bool invertColors);
	// 3. Stitching:
	// Loads two BMP files, combines them horizontally (if horizontal == true) or vertically
	// (if horizontal == false), and saves the result to outputPngPath as aPNG.
	bool StitchImages(const std::string & inputBmpPathA,
		const std::string & inputBmpPathB,
		const std::string & outputPngPath,
		bool horizontal);
	// 4. Sub-canvas Operations:
	bool CropAndSave(const std::string& inputBmpPath,
		const std::string& outputPngPath,
		int x, int y, int w, int h);
	// Overwrites pixels of the base image with the overlay.
	bool PasteImage(const std::string& baseBmpPath,
		const std::string& overlayBmpPath,
		const std::string& outputPngPath,
		int destX, int destY);
	// Overload: overlay pixels equal to (keyR, keyG, keyB) are treated as transparent.
	bool PasteImage(const std::string& baseBmpPath,
		const std::string& overlayBmpPath,
		const std::string& outputPngPath,
		int destX, int destY,
		uint8_t keyR, uint8_t keyG, uint8_t keyB);
	// 5. Geometry:
	// Loads a BMP, applies geometric transform (0 = FlipH, 1 = FlipV, 2 = Rotate90CW), and saves as a PNG.
	bool TransformGeometry(const std::string& inputBmpPath, const std::string& outputPngPath, int transformType);
	// 6. Convolution:
	// Loads a BMP, applies a 2D spatial convolution with an arbitrary square kernel, and saves as a PNG.
	bool ApplyConvolution(const std::string& inputBmpPath, const std::string& outputPngPath, const float* kernelWeights, int kernelSize);
	// You may add private members and helper functions.
};

inline bool ImageProcessing::TranscodeToBMP(const std::string& inputPngJpgPath, const std::string& outputBmpPath) {
	int width = 0;
	int height = 0;
	int channels = 0;

	//Decompress PNG or JPG into a temporary C buffer
	unsigned char* rawBytes = stbi_load(inputPngJpgPath.c_str(), &width, &height, &channels, 3);
		if (rawBytes == nullptr || width <= 0 || height <= 0) {
			return false;
		}

	// Ingest raw bytes into our Canvas
	Canvas canvas(0, 0);
		canvas.loadFromRaw(rawBytes, width, height, width * 3);

		//Immediately free the temporary buffer from stbi_load
		stbi_image_free(rawBytes);

		//Write to BMP using our handwritten writer
		return writeBMP(outputBmpPath, canvas);
}

inline bool ImageProcessing::ProcessSingleImage(const std::string& inputBmpPath,
                                                const std::string& outputPngPath,
                                                float brightnessFactor,
                                                bool invertColors) {
    //Read input BMP into a canvas
    Canvas canvas(0, 0);
    if (!readBMP(inputBmpPath, canvas)) {
        return false;
    }

    //Brightness is applied first
	Canvas brightCanvas = canvas.scaleBrightness(brightnessFactor);
	canvas.copyFrom(brightCanvas);

	if (invertColors) {
		Canvas invCanvas = canvas.invertColors();
		canvas.copyFrom(invCanvas);
	}
    //Save to output PNG
    int status = stbi_write_png(outputPngPath.c_str(),
                                canvas.getWidth(),
                                canvas.getHeight(),
                                3,
                                canvas.getRawData(),
                                canvas.getWidth() * 3);

	if (status != 0) {
		return true;
	}
	else {
		return false;
	}
}

inline bool ImageProcessing::ProcessSingleImage(const std::string& inputBmpPath,
                                                const std::string& outputPngPath,
                                                float rFactor, float gFactor, float bFactor,
                                                bool invertColors) {
    //Read input BMP into a canvas
    Canvas canvas(0, 0);
    if (!readBMP(inputBmpPath, canvas)) {
        return false;
    }

    //Brightness applied first with independent factors
	Canvas brightCanvas = canvas.scaleBrightness(rFactor, gFactor, bFactor);
	canvas.copyFrom(brightCanvas);

	if (invertColors) {
		Canvas invCanvas = canvas.invertColors();
		canvas.copyFrom(invCanvas);
	}

    //Save to output PNG
    int status = stbi_write_png(outputPngPath.c_str(), canvas.getWidth(), canvas.getHeight(),3 ,canvas.getRawData(), canvas.getWidth() * 3);

	if (status != 0) {
		return true;
	}
	else {
		return false;
	}
}

inline bool ImageProcessing::StitchImages(const std::string& inputBmpPathA,
	const std::string& inputBmpPathB,
	const std::string& outputPngPath,
	bool horizontal) {
	Canvas canvasA(0, 0);
	Canvas canvasB(0, 0);

	if (!readBMP(inputBmpPathA, canvasA) || !readBMP(inputBmpPathB, canvasB)) {
		return false;
	}

	Canvas result(0, 0);
	if (horizontal) {
		Canvas stitched = canvasA.stitchHorizontal(canvasB);
		result.copyFrom(stitched);
	}
	else {
		Canvas stacked = canvasA.stackVertical(canvasB);
		result.copyFrom(stacked);
	}

	int status = stbi_write_png(outputPngPath.c_str(),
		result.getWidth(),
		result.getHeight(),
		3,
		result.getRawData(),
		result.getWidth() * 3);

	if (status != 0) {
		return true;
	}
	else {
		return false;
	}
}

inline bool ImageProcessing::CropAndSave(const std::string& inputBmpPath,
				 const std::string& outputPngPath,
				 int x, int y, int w, int h) {

	if (w <= 0 || h <= 0) {
		return false;
	}

	Canvas canvas(0, 0);
	if (!readBMP(inputBmpPath, canvas)) {
		return false;
	}

	Canvas cropped = canvas.crop(x, y, w, h);

	if (cropped.getWidth() <= 0 || cropped.getHeight() <= 0 || cropped.getRawData() == nullptr) {
		return false;
	}

	int status = stbi_write_png(outputPngPath.c_str(), canvas.getWidth(), canvas.getHeight(), 3, canvas.getRawData(), canvas.getWidth() * 3);


	if (status != 0) {
		return true;
	}
	else {
		return false;
	}
}

inline bool ImageProcessing::PasteImage(const std::string& baseBmpPath,
	const std::string& overlayBmpPath,
	const std::string& outputPngPath,
	int destX, int destY) {
	Canvas base(0, 0);
	Canvas overlay(0, 0);

	//Load both BMP files; fail if either cannot be read
	if (!readBMP(baseBmpPath, base) || !readBMP(overlayBmpPath, overlay)) {
		return false;
	}

	// Stamp overlay onto base in-place
	base.paste(overlay, destX, destY);

	// Write modified base canvas to PNG
	int status = stbi_write_png(outputPngPath.c_str(),
		base.getWidth(),
		base.getHeight(),
		3,
		base.getRawData(),
		base.getWidth() * 3);

	return (status != 0);
}

inline bool ImageProcessing::PasteImage(const std::string& baseBmpPath,
	const std::string& overlayBmpPath,
	const std::string& outputPngPath,
	int destX, int destY,
	uint8_t keyR, uint8_t keyG, uint8_t keyB) {
	Canvas base(0, 0);
	Canvas overlay(0, 0);

	// Load both BMP files; fail if either cannot be read
	if (!readBMP(baseBmpPath, base) || !readBMP(overlayBmpPath, overlay)) {
		return false;
	}

	//Construct key and stamp overlay onto base in-place, skipping transparent pixels
	Pixel transparentKey = { keyR, keyG, keyB };
	base.paste(overlay, destX, destY, transparentKey);

	// Write modified base canvas to PNG
	int status = stbi_write_png(outputPngPath.c_str(),
		base.getWidth(),
		base.getHeight(),
		3,
		base.getRawData(),
		base.getWidth() * 3);

	if (status != 0) {
		return true;
	}
	else {
		return false;
	}
}

inline bool ImageProcessing::TransformGeometry(const std::string& inputBmpPath,
	const std::string& outputPngPath,
	int transformType) {
	//transformation 0 = FlipH, 1 = FlipV, 2 = Rotate90CW
	if (transformType < 0 || transformType > 2) {
		return false;
	}

	// Load the input BMP file into a Canvas
	Canvas canvas(0, 0);
	if (!readBMP(inputBmpPath, canvas)) {
		return false;
	}

	//Apply the requested geometric transformation
	Canvas transformed(0, 0);
	if (transformType == 0) {
		Canvas res = canvas.flipHorizontal();
		transformed.copyFrom(res);
	}
	else if (transformType == 1) {
		Canvas res = canvas.flipVertical();
		transformed.copyFrom(res);
	}
	else if (transformType == 2) {
		Canvas res = canvas.rotate90Clockwise();
		transformed.copyFrom(res);
	}

	// Save the transformed canvas as a PNG
	int status = stbi_write_png(outputPngPath.c_str(),
		transformed.getWidth(),
		transformed.getHeight(),
		3,
		transformed.getRawData(),
		transformed.getWidth() * 3);

	if (status != 0) {
		return true;
	}
	else {
		return false;
	}
}

inline bool ImageProcessing::ApplyConvolution(const std::string& inputBmpPath,
	const std::string& outputPngPath,
	const float* kernelWeights,
	int kernelSize) {

	if (kernelWeights == nullptr || kernelSize < 1 || (kernelSize % 2 == 0)) {
		return false;
	}

	//Read source BMP file
	Canvas canvas(0, 0);
	if (!readBMP(inputBmpPath, canvas)) {
		return false;
	}

	// Apply the 2D spatial convolution filter
	Canvas filtered = canvas.applyFilter(kernelWeights, kernelSize);
	if (filtered.getWidth() <= 0 || filtered.getHeight() <= 0 || filtered.getRawData() == nullptr) {
		return false;
	}

	// Save to output PNG
	int status = stbi_write_png(outputPngPath.c_str(),
		filtered.getWidth(),
		filtered.getHeight(),
		3,
		filtered.getRawData(),
		filtered.getWidth() * 3);

	if()

		if (status != 0) {
			return true;
		}
		else {
			return false;
		}
}

#endif // IMAGE_PROCESSING_H