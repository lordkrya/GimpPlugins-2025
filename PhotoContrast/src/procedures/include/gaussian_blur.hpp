#ifndef DEFENDEF_PHOTOCONTRAST_GAUSSIAN_BLUR
#define DEFENDEF_PHOTOCONTRAST_GAUSSIAN_BLUR

#include <libgimp/gimp.h>
#include <libgimp/gimpui.h>

#include "main.hpp"


namespace photo_contrast {

struct gausBlurCfg {
    public:
        ~gausBlurCfg() = default;
        gausBlurCfg() = default;
        gausBlurCfg(const gausBlurCfg& opt) = default;
        gausBlurCfg(gausBlurCfg&& opt) = default;
        gausBlurCfg(size_t rad, float sig) noexcept: kernel_radius(rad), sigma(sig) {}

        friend void swap(gausBlurCfg& first, gausBlurCfg& second) noexcept;

        gausBlurCfg& operator = (const gausBlurCfg& opt) {
            gausBlurCfg tmp(opt);
            swap(*this, tmp);
            return *this;
        }
        gausBlurCfg& operator = (gausBlurCfg&& opt) noexcept {
            swap(*this, opt);
            return *this;
        }

        size_t kernel_radius = 2;
		float sigma = 1.0;
};

inline void swap(gausBlurCfg& first, gausBlurCfg& second) noexcept {
    using std::swap;
    swap(first.kernel_radius, second.kernel_radius);
    swap(first.sigma, second.sigma);
}

}
using namespace photo_contrast;


GimpValueArray* photo_contrast_gaussian_blur_run(GimpProcedure *procedure,
												GimpImage *image,
												GimpDrawable **drawables,
												gausBlurCfg& cfg);

GimpValueArray* photo_contrast_gaussian_blur	(GimpProcedure *procedure,
												GimpRunMode run_mode,
												GimpImage *image,
												GimpDrawable **drawables,
												GimpProcedureConfig *config,
												gpointer run_data);

#endif
