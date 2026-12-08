#ifndef KERNEL_H
#define KERNEL_H
struct Kernel {
	int size; // Dimension of the square kernel (e.g., 3 for a 3x3 filter)
	// Dynamically allocated 1D heap array of size * size floating-point values
	float* weights;
};
#endif // KERNEL_H