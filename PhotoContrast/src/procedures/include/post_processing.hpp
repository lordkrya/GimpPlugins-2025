#ifndef DEFENDEF_PHOTOCONTRAST_POST_PROCESSING
#define DEFENDEF_PHOTOCONTRAST_POST_PROCESSING

#include <libgimp/gimp.h>
#include <libgimp/gimpui.h>

#include <functional>

#include "main.hpp"

namespace photo_contrast {

float dilation(float y, float x);

float erosion(float y, float x);

struct postProcCfg {
    public:
        ~postProcCfg() = default;
        postProcCfg() = default;
        postProcCfg(const postProcCfg& opt) = default;
        postProcCfg(postProcCfg&& opt) = default;

        friend void swap(postProcCfg& first, postProcCfg& second) noexcept;

        postProcCfg& operator = (const postProcCfg& opt) {
            postProcCfg tmp(opt);
            swap(*this, tmp);
            return *this;
        }
        postProcCfg& operator = (postProcCfg&& opt) noexcept {
            swap(*this, opt);
            return *this;
        }

        void setKernelRadius(size_t kr) noexcept {
            kernel_radius = kr;
        }

        void setOption(std::function<float(float, float)> opt, float fill) {
            option = opt;
            fillingOpt = fill;
        }

        size_t getKernelRadius() const noexcept { return kernel_radius; }
        std::function<float(float, float)> getOption() const noexcept { return option; }
        float getFillingOpt() const noexcept { return fillingOpt; }

    private:
        size_t kernel_radius = 1;

        std::function<float(float, float)> option = dilation;
        float fillingOpt = 0;
};

inline void swap(postProcCfg& first, postProcCfg& second) noexcept {
    using std::swap;
    swap(first.kernel_radius, second.kernel_radius);
    swap(first.option, second.option);
    swap(first.fillingOpt, second.fillingOpt);
}

}

using namespace photo_contrast;

GimpValueArray* photo_contrast_post_processing_run  (GimpProcedure *procedure,
                                                    GimpImage *image,
                                                    GimpDrawable **drawables,
                                                    postProcCfg &cfg);

GimpValueArray* photo_contrast_post_processing	(GimpProcedure *procedure,
												GimpRunMode run_mode,
												GimpImage *image,
												GimpDrawable **drawables,
												GimpProcedureConfig *config,
												gpointer run_data);

#endif
