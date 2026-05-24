#ifndef DEFENDER_RECOGNIZINGBARCODE_GRAYSCALE
#define DEFENDER_RECOGNIZINGBARCODE_GRAYSCALE

#include <libgimp/gimp.h>
#include <libgimp/gimpui.h>

#include "main.hpp"


namespace recognizing_barcode {

enum class grayscaleOption {
    NewImage,
    NewChannel,
    PseudoGrayscale,
    AutoConvert
};

struct grayscaleCfg {
    public:
        ~grayscaleCfg() = default;
        grayscaleCfg() = default;
        grayscaleCfg(const grayscaleCfg& opt) = default;
        grayscaleCfg(grayscaleCfg&& opt) = default;
        grayscaleCfg(grayscaleOption opt) noexcept: option(opt) {}

        friend void swap(grayscaleCfg& first, grayscaleCfg& second) noexcept;

        grayscaleCfg& operator = (const grayscaleCfg& opt) {
            grayscaleCfg tmp(opt);
            swap(*this, tmp);
            return *this;
        }
        grayscaleCfg& operator = (grayscaleCfg&& opt) noexcept {
            swap(*this, opt);
            return *this;
        }

        grayscaleOption option = grayscaleOption::AutoConvert;
        // При необходимости можно добавить ещё.
        // Например выбор формата сохранения: float, char
};

inline void swap(grayscaleCfg& first, grayscaleCfg& second) noexcept {
    using std::swap;
    swap(first.option, second.option);
}

}
using namespace recognizing_barcode;

GimpValueArray* recognizing_barcode_grayscale_run          (GimpProcedure      *procedure,
                                                            GimpImage           *image,
                                                            GimpDrawable        **drawables,
                                                            grayscaleCfg&       selected_option);

GimpValueArray* recognizing_barcode_grayscale              (GimpProcedure     	*procedure,
															GimpRunMode         run_mode,
															GimpImage           *image,
															GimpDrawable        **drawables,
															GimpProcedureConfig *config,
															gpointer            run_data);

#endif
