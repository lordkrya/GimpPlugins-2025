#ifndef DEFENDEF_PHOTOCONTRAST_PHOTO_CONTRAST
#define DEFENDEF_PHOTOCONTRAST_PHOTO_CONTRAST

#include <vector>
#include <cmath>
#include <stdexcept>

#include <libgimp/gimp.h>
#include <libgimp/gimpui.h>

#include "main.hpp"

namespace photo_contrast {


template<typename T>
class disLaplaceOp {
    public:
        ~disLaplaceOp() = default;
        disLaplaceOp() = default;
        disLaplaceOp(const disLaplaceOp& opt) = default;
        disLaplaceOp(disLaplaceOp&& opt) = default;

        template<typename U>
        friend void swap(disLaplaceOp<U>& first, disLaplaceOp<U>& second) noexcept;

        disLaplaceOp& operator = (const disLaplaceOp& opt) {
            disLaplaceOp tmp(opt);
            swap(*this, tmp);
            return *this;
        }
        disLaplaceOp& operator = (disLaplaceOp&& opt) noexcept {
            swap(*this, opt);
            return *this;
        }

        disLaplaceOp(std::vector<T>&& matrix) {
            size_t N = std::sqrt(matrix.size());
            if (N*N != matrix.size())
                throw std::length_error("The matrix is not square");

            if (N % 2 == 0)
                throw std::length_error("the matrix is not the kernel");
            
            matrix_ = std::move(matrix);
            R_ = (N - 1) / 2;
        }

        std::vector<T> calculate(T* ptr, int y, int x, int width, int height, int nc, int max_c) const {
            std::vector<T> result(nc, T(0));
            size_t N = 2 * R_ + 1;

            for (int dy = -R_; dy <= static_cast<int>(R_); dy++) {
                for (int dx = -R_; dx <= static_cast<int>(R_); dx++) {
                    size_t matInd = (R_+dy) * N  + (R_+dx);

                    for (int c = 0; c < nc; c++) {
                        size_t sample_y = CLAMP(y + dy, 0, height - 1);
                        size_t sample_x = CLAMP(x + dx, 0, width - 1);

                        size_t index = (sample_y * width + sample_x) * max_c + c;
                        result[c] += ptr[index] * matrix_[matInd];
                    }
                }
            }
            return result;
        }

    private:
        std::vector<T> matrix_ = {};
        size_t R_ = 0;
};

template<typename T>
void swap(disLaplaceOp<T>& first, disLaplaceOp<T>& second) noexcept {
    using std::swap;
    swap(first.matrix_, second.matrix_);
    swap(first.R_, second.R_);
}


struct photoContProcCfg {
    public:
        ~photoContProcCfg() = default;
        photoContProcCfg() = default;
        photoContProcCfg(const photoContProcCfg& opt) = default;
        photoContProcCfg(photoContProcCfg&& opt) = default;

        friend void swap(photoContProcCfg& first, photoContProcCfg& second) noexcept;

        photoContProcCfg& operator = (const photoContProcCfg& opt) {
            photoContProcCfg tmp(opt);
            swap(*this, tmp);
            return *this;
        }
        photoContProcCfg& operator = (photoContProcCfg&& opt) noexcept {
            swap(*this, opt);
            return *this;
        }

        disLaplaceOp<float> oper = {};

        float norm = 1.0f;
};

inline void swap(photoContProcCfg& first, photoContProcCfg& second) noexcept {
    using std::swap;
    swap(first.oper, second.oper);
    swap(first.norm, second.norm);
}

}

using namespace photo_contrast;

GimpValueArray* photo_contrast_photo_contrast_run   (GimpProcedure *procedure,
                                                    GimpImage *image,
                                                    GimpDrawable **drawables,
                                                    photoContProcCfg &cfg);

GimpValueArray* photo_contrast_photo_contrast	(GimpProcedure *procedure,
												GimpRunMode run_mode,
												GimpImage *image,
												GimpDrawable **drawables,
												GimpProcedureConfig *config,
												gpointer run_data);

#endif
