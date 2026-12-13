// Bonus: Ray Tracing, Sampling and Reconstruction (checkerboard + FFT)
//
//  1. Ray trace a checkerboard-only scene (no spheres), with an adjustable square size.
//  2. Compute the 2D DFT of the image with FFTW (fftw_plan_dft_r2c_2d + fftw_execute).
//  3. Find the highest frequency in the scene and, by Nyquist, the needed sampling rate.
//  4. Ray trace again at that sampling rate (k x k rays per pixel, averaged).
//  5. Compute the DFT of the new image.
//  6. Compare.
//
// Lecture (Image Processing): no information is lost if the sample rate is greater than
// twice the highest frequency (Nyquist rate); too few samples give aliasing.
// Lecture (Ray Tracing): shoot more than one ray through each pixel and average their color.
//
// Usage: fft_bonus [scene] [image size N] [square size] [threshold]
//   defaults: scenes/checker.txt  256  0.006  0.10

#include <stb/stb_image_write.h>
#include <fftw3.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "RayTracer.h"
#include "Scene.h"

// The "true" image is approximated by rendering at HIRES_FACTOR times the resolution
// (lecture: "Hires rendering"). Frequencies up to HIRES_FACTOR / 2 cycles per pixel can be seen.
const int HIRES_FACTOR = 16;

// Gray image, values in [0, 1], row by row
struct GrayImage {
    int w = 0, h = 0;
    std::vector<double> v;
    double& at(int x, int y) { return v[y * w + x]; }
    double  at(int x, int y) const { return v[y * w + x]; }
};

// Ray trace the scene into a gray image with k x k rays per pixel
static GrayImage render(const Scene& scene, int w, int h, int k) {
    RayTracer tracer(scene, w, h, false, k);
    std::vector<unsigned char> rgb = tracer.render();
    GrayImage g; g.w = w; g.h = h; g.v.resize(w * h);
    for (int i = 0; i < w * h; i++)
        g.v[i] = (rgb[3 * i] + rgb[3 * i + 1] + rgb[3 * i + 2]) / (3.0 * 255.0);
    return g;
}

// Average each f x f block (box reconstruction of a high resolution image to a smaller one)
static GrayImage downsample(const GrayImage& src, int f) {
    GrayImage g; g.w = src.w / f; g.h = src.h / f; g.v.assign(g.w * g.h, 0.0);
    for (int y = 0; y < g.h; y++)
        for (int x = 0; x < g.w; x++) {
            double sum = 0.0;
            for (int j = 0; j < f; j++)
                for (int i = 0; i < f; i++) sum += src.at(x * f + i, y * f + j);
            g.at(x, y) = sum / (f * f);
        }
    return g;
}

// Magnitudes |F(u, v)| of the 2D DFT of an image, as a full w x h array.
// FFTW's real-to-complex transform stores only half (w/2 + 1 columns);
// the other half follows from symmetry: F(u, v) = conj(F(-u, -v)).
static std::vector<double> dftMagnitude(const GrayImage& img) {
    const int w = img.w, h = img.h, half = w / 2 + 1;

    // Remove the mean first, so the DC term (average brightness) does not hide everything else
    double mean = 0.0;
    for (double x : img.v) mean += x;
    mean /= img.v.size();

    double* in = fftw_alloc_real((size_t)w * h);
    fftw_complex* out = fftw_alloc_complex((size_t)h * half);
    for (int i = 0; i < w * h; i++) in[i] = img.v[i] - mean;

    fftw_plan plan = fftw_plan_dft_r2c_2d(h, w, in, out, FFTW_ESTIMATE);   // rows, columns
    fftw_execute(plan);

    std::vector<double> mag((size_t)w * h);
    for (int v = 0; v < h; v++)
        for (int u = 0; u < w; u++) {
            int uu = u, vv = v;
            if (u >= half) { uu = w - u; vv = (h - v) % h; }   // use the stored symmetric entry
            const fftw_complex& c = out[(size_t)vv * half + uu];
            mag[(size_t)v * w + u] = std::sqrt(c[0] * c[0] + c[1] * c[1]);
        }

    fftw_destroy_plan(plan);
    fftw_free(in);
    fftw_free(out);
    return mag;
}

// DFT index -> signed frequency index (indices above n/2 are negative frequencies)
static int signedIndex(int i, int n) { return (i <= n / 2) ? i : i - n; }

// Save a gray image as PNG
static void savePNG(const std::string& path, const GrayImage& g) {
    std::vector<unsigned char> bytes(g.w * g.h);
    for (int i = 0; i < g.w * g.h; i++)
        bytes[i] = (unsigned char)(std::clamp(g.v[i], 0.0, 1.0) * 255.0);
    stbi_write_png(path.c_str(), g.w, g.h, 1, bytes.data(), g.w);
}

// Save a spectrum as PNG: log(1 + |F|), zero frequency moved to the center
static void saveSpectrum(const std::string& path, const std::vector<double>& mag, int w, int h, double maxLog) {
    GrayImage g; g.w = w; g.h = h; g.v.resize(w * h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int sx = (x + w / 2) % w, sy = (y + h / 2) % h;   // shift the center
            g.at(x, y) = std::log1p(mag[(size_t)sy * w + sx]) / maxLog;
        }
    savePNG(path, g);
}

// Root mean square difference between two images, in gray levels (0..255)
static double rmse(const GrayImage& a, const GrayImage& b) {
    double s = 0.0;
    for (size_t i = 0; i < a.v.size(); i++) s += (a.v[i] - b.v[i]) * (a.v[i] - b.v[i]);
    return 255.0 * std::sqrt(s / a.v.size());
}

// Share of spectrum energy at frequencies above 'limit' cycles per pixel (on either axis)
static double energyAbove(const std::vector<double>& mag, int w, int h, double cyclesPerUnitIndex, double limit) {
    double total = 0.0, above = 0.0;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            double e = mag[(size_t)y * w + x] * mag[(size_t)y * w + x];
            double fx = std::abs(signedIndex(x, w)) * cyclesPerUnitIndex;
            double fy = std::abs(signedIndex(y, h)) * cyclesPerUnitIndex;
            total += e;
            if (std::max(fx, fy) > limit) above += e;
        }
    return total > 0.0 ? above / total : 0.0;
}

int main(int argc, char* argv[]) {
    std::string scenePath = argc > 1 ? argv[1] : "scenes/checker.txt";
    int    N         = argc > 2 ? std::atoi(argv[2]) : 256;      // output image size (N x N)
    float  square    = argc > 3 ? (float)std::atof(argv[3]) : 0.006f;   // checkerboard square size
    double threshold = argc > 4 ? std::atof(argv[4]) : 0.10;     // "significant" = this share of the strongest peak

    Scene scene;
    if (!scene.load(scenePath)) return 1;
    scene.checkerScale = square;

    std::filesystem::create_directories("output/fft");
    std::ofstream report("output/fft/report.txt");
    auto out = [&](const std::string& line) { std::cout << line << "\n"; report << line << "\n"; };
    char buf[256];

    snprintf(buf, sizeof buf, "Scene %s, image %dx%d, square size %g", scenePath.c_str(), N, N, square);
    out(buf);

    // ---- Step 1-2: high resolution render and its spectrum, to see the real frequencies ----
    const int M = N * HIRES_FACTOR;
    GrayImage hires = render(scene, M, M, 1);
    std::vector<double> hiresMag = dftMagnitude(hires);

    // Frequencies are measured in cycles per pixel of the N x N image:
    // DFT index i of the M x M image spans the whole picture i times = i / N cycles per pixel.
    const double perIndex = 1.0 / N;

    // Strongest non-DC component, then the highest frequency that still has
    // at least 'threshold' of its magnitude (per axis, because pixels sample a square grid)
    double peak = 0.0;
    for (int y = 0; y < M; y++)
        for (int x = 0; x < M; x++)
            if (x || y) peak = std::max(peak, hiresMag[(size_t)y * M + x]);
    double fMax = 0.0;
    for (int y = 0; y < M; y++)
        for (int x = 0; x < M; x++)
            if ((x || y) && hiresMag[(size_t)y * M + x] >= threshold * peak) {
                double fx = std::abs(signedIndex(x, M)) * perIndex;
                double fy = std::abs(signedIndex(y, M)) * perIndex;
                fMax = std::max(fMax, std::max(fx, fy));
            }

    // ---- Step 3: Nyquist ----
    // One ray per pixel = 1 sample per pixel, which can only represent frequencies below 0.5.
    // We need more than 2 * fMax samples per pixel on each axis.
    int k = (int)std::floor(2.0 * fMax) + 1;
    snprintf(buf, sizeof buf, "Highest significant frequency: %.3f cycles/pixel (threshold %.0f%% of the peak)", fMax, threshold * 100);
    out(buf);
    snprintf(buf, sizeof buf, "One ray per pixel can represent up to 0.5 cycles/pixel -> %s",
             fMax < 0.5 ? "enough, no aliasing expected" : "too few samples, aliasing expected");
    out(buf);
    snprintf(buf, sizeof buf, "Nyquist: need more than 2 x %.3f = %.3f samples per pixel per axis -> k = %d (%d rays per pixel)",
             fMax, 2 * fMax, k, k * k);
    out(buf);
    if (fMax > HIRES_FACTOR / 2.0 * 0.9) out("Warning: fMax is close to what the high resolution render can show; increase HIRES_FACTOR.");

    // ---- Step 4: render N x N with 1 ray per pixel and with k x k rays per pixel ----
    GrayImage oneRay = render(scene, N, N, 1);
    GrayImage kRays  = render(scene, N, N, k);
    GrayImage ref    = downsample(hires, HIRES_FACTOR);   // reference: the high resolution image averaged per pixel

    // ---- Step 5: spectra ----
    std::vector<double> magOne = dftMagnitude(oneRay);
    std::vector<double> magK   = dftMagnitude(kRays);
    std::vector<double> magRef = dftMagnitude(ref);

    // ---- Step 6: compare ----
    // Image difference from the reference, and how much of the spectrum differs from the reference
    auto spectrumDiff = [&](const std::vector<double>& m) {
        double d = 0.0, r = 0.0;
        for (size_t i = 0; i < m.size(); i++) { d += (m[i] - magRef[i]) * (m[i] - magRef[i]); r += magRef[i] * magRef[i]; }
        return std::sqrt(d / r);
    };
    out("");
    out("Comparison with the reference (high resolution image averaged per pixel):");
    snprintf(buf, sizeof buf, "  1 ray per pixel:   image RMSE %6.2f gray levels, spectrum difference %6.1f%%",
             rmse(oneRay, ref), 100 * spectrumDiff(magOne));
    out(buf);
    snprintf(buf, sizeof buf, "  %dx%d rays per pixel: image RMSE %6.2f gray levels, spectrum difference %6.1f%%",
             k, k, rmse(kRays, ref), 100 * spectrumDiff(magK));
    out(buf);
    snprintf(buf, sizeof buf, "High resolution spectrum: %.1f%% of the energy is above 0.5 cycles/pixel (lost or aliased with 1 ray per pixel)",
             100 * energyAbove(hiresMag, M, M, perIndex, 0.5));
    out(buf);

    // How the error drops as the number of rays per pixel grows
    out("");
    out("Rays per pixel vs. error (image RMSE in gray levels, spectrum difference):");
    for (int kk : {1, 2, 3, 4, 6, 8, k}) {
        if (kk > k) continue;
        GrayImage img = render(scene, N, N, kk);
        snprintf(buf, sizeof buf, "  %2dx%-2d  %6.2f   %6.1f%%%s", kk, kk, rmse(img, ref),
                 100 * spectrumDiff(dftMagnitude(img)), kk == k ? "   <- Nyquist" : "");
        out(buf);
        if (kk == k) break;
    }

    // Save images and spectra (same brightness scale for all three spectra)
    double maxLog = 0.0;
    for (const auto* m : {&magOne, &magK, &magRef})
        for (double x : *m) maxLog = std::max(maxLog, std::log1p(x));
    savePNG("output/fft/image_1ray.png", oneRay);
    savePNG("output/fft/image_" + std::to_string(k) + "x" + std::to_string(k) + "rays.png", kRays);
    savePNG("output/fft/image_reference.png", ref);
    saveSpectrum("output/fft/spectrum_1ray.png", magOne, N, N, maxLog);
    saveSpectrum("output/fft/spectrum_" + std::to_string(k) + "x" + std::to_string(k) + "rays.png", magK, N, N, maxLog);
    saveSpectrum("output/fft/spectrum_reference.png", magRef, N, N, maxLog);
    out("");
    out("Saved images, spectra and this report in output/fft/");
    return 0;
}
