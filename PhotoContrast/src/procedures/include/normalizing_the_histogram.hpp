#ifndef DEFENDEF_PHOTOCONTRAST_NORMALIZING_THE_HISTOGRAM
#define DEFENDEF_PHOTOCONTRAST_NORMALIZING_THE_HISTOGRAM

#include <libgimp/gimp.h>
#include <libgimp/gimpui.h>

#include <functional>

#include "main.hpp"

namespace photo_contrast {

float standartCurve(float x);

float STypeCurve(float x);

struct normHistCfg {
    public:
        ~normHistCfg() = default;
        normHistCfg() = default;
        normHistCfg(const normHistCfg& opt) = default;
        normHistCfg(normHistCfg&& opt) = default;

        friend void swap(normHistCfg& first, normHistCfg& second) noexcept;

        normHistCfg& operator = (const normHistCfg& opt) {
            normHistCfg tmp(opt);
            swap(*this, tmp);
            return *this;
        }
        normHistCfg& operator = (normHistCfg&& opt) noexcept {
            swap(*this, opt);
            return *this;
        }

        float minCut = 0.0f;
        float maxCut = 0.0f;

        std::function<float(float)> curve = standartCurve;
};

inline void swap(normHistCfg& first, normHistCfg& second) noexcept {
    using std::swap;
    swap(first.minCut, second.minCut);
    swap(first.maxCut, second.maxCut);
    swap(first.curve, second.curve);
}

}

using namespace photo_contrast;

GimpValueArray* photo_contrast_normalizing_the_histogram_run(GimpProcedure *procedure,
                                                            GimpImage *image,
                                                            GimpDrawable **drawables,
                                                            normHistCfg& cfg);

GimpValueArray* photo_contrast_normalizing_the_histogram	(GimpProcedure *procedure,
                                                            GimpRunMode run_mode,
                                                            GimpImage *image,
                                                            GimpDrawable **drawables,
                                                            GimpProcedureConfig *config,
                                                            gpointer run_data);

#endif
