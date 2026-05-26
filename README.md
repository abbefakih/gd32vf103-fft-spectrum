# gd32vf103-fft-spectrum

Real-time FFT spectrum analyzer and Inverse FFT signal visualizer implemented in fixed-point math on the GD32VF103 RISC-V microcontroller, featuring CORDIC optimization and live LCD rendering.

##  Project Overview
This project transforms the **GD32VF103 RISC-V microcontroller** into a high-performance, real-time audio and signal processing unit. It samples analog signals, computes a forward Fast Fourier Transform (FFT) to display the frequency spectrum, and performs an Inverse FFT (IFFT) to reconstruct and visualize the original signal path back onto the onboard LCD screen. 

To achieve maximum performance on a microcontoller without a native floating-point unit (FPU), the entire DSP pipeline is engineered from scratch using **16-bit/32-bit fixed-point math** and highly optimized **CORDIC (Coordinate Rotation Digital Computer)** algorithms for trigonometric calculations.

---

## Features
* **Dual-Mode Visualization**: Real-time switching between FFT magnitude spectrum (Frequency Domain) and IFFT signal reconstruction (Time Domain).
* **Fixed-Point DSP Engine**: Radix-2 Cooley-Tukey FFT implementation entirely driven by integer arithmetic to avoid FPU overhead.
* **CORDIC Optimization**: Ultra-fast calculation of sine, cosine, and complex magnitudes without utilizing heavy `math.h` look-up tables or floating-point functions.
* **DMA-Backed Sampling**: High-frequency ADC sampling hardware-driven by timers and transferred via Direct Memory Access (DMA) to ensure zero CPU jitter during acquisition.
* **Smooth LCD Rendering**: DMA-accelerated SPI communication rendering clear waveforms and audio bars onto the on-board ST7789/ILI9341 LCD.

---

## System Architecture

### 1. Data Acquisition (Time Domain)
* **Sensor Input**: ADC0 / Channel 1 (Configured for continuous conversion or Timer trigger).
* **Sampling Rate**: Configurable up to 44.1 kHz / 48 kHz for standard audio band analysis.
* **Buffer Management**: Double-buffering ping-pong scheme driven by DMA transfer interrupts to process data concurrently while capturing the next frame.

### 2. Processing Pipeline (DSP)
