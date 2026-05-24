#ifndef DEFENDER_BAR_CODE
#define DEFENDER_BAR_CODE

#include <vector>
#include <stdexcept>
#include <algorithm>

#include <libgimp/gimp.h>
#include <libgimp/gimpui.h>

#include "grayscale.hpp"
#include "ScharrOperator.hpp"
#include "contrastMatrixAnalyzer.hpp"
#include "genRectangle.hpp"
#include "recognizer.hpp"
#include "main.hpp"

namespace recognizing_barcode {

class barCodeCfg {
public:

    ~barCodeCfg() = default;
    barCodeCfg() = default;
    barCodeCfg(const barCodeCfg& opt) = default;
    barCodeCfg(barCodeCfg&& opt) = default;

    friend void swap(barCodeCfg& first, barCodeCfg& second) noexcept;

    barCodeCfg& operator=(const barCodeCfg& opt) {
        barCodeCfg tmp(opt);
        swap(*this, tmp);
        return *this;
    }
    barCodeCfg& operator=(barCodeCfg&& opt) noexcept {
        swap(*this, opt);
        return *this;
    }

    float pixel_threshold = 0.2f;      // Порог для отдельного пикселя (0-1)
    unsigned int min_contrast_pixels = 10;       // Минимальное количество контрастных пикселей в области
    size_t region_size = 10;              // Размер области (квадрата) в пикселях
    bool log = true;
    bool draw = true;
    unsigned int NLines = 10;
};

inline void swap(barCodeCfg& first, barCodeCfg& second) noexcept {
    using std::swap;
    swap(first.pixel_threshold, second.pixel_threshold);
    swap(first.min_contrast_pixels, second.min_contrast_pixels);
    swap(first.region_size, second.region_size);
    swap(first.log, second.log);
    swap(first.draw, second.draw);
    swap(first.NLines, second.NLines);
}

}



using namespace recognizing_barcode;

GimpValueArray* recognizing_barcode_bar_code_run(
    GimpProcedure* procedure,
    GimpImage* image,
    GimpDrawable** drawables,
    barCodeCfg& cfg);

GimpValueArray* recognizing_barcode_bar_code(
    GimpProcedure* procedure,
    GimpRunMode run_mode,
    GimpImage* image,
    GimpDrawable** drawables,
    GimpProcedureConfig* config,
    gpointer run_data);

#endif
