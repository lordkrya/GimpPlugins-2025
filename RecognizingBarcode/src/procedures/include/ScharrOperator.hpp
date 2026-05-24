#ifndef DEFENDER_RECOGNIZINGBARCODE_SCHARR_OPERATOR
#define DEFENDER_RECOGNIZINGBARCODE_SCHARR_OPERATOR

#include <vector>
#include <cmath>
#include <stdexcept>
#include <algorithm>

#include <libgimp/gimp.h>
#include <libgimp/gimpui.h>

#include "main.hpp"


#define KERNEL_SCHARR_OPERATOR   -3,  0,   3, \
                                -10,  0,  10, \
                                 -3,  0,   3

#define KERNEL_SCHARR_OPERATOR_INV  -3, -10, -3, \
                                     0,   0,  0, \
                                     3,  10,  3

namespace recognizing_barcode {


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
            std::vector<T> result(nc, T());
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


struct SchOpProcCfg {
    public:
        ~SchOpProcCfg() = default;
        SchOpProcCfg(): norm(0.05f) {
            std::vector<float> kernel = { KERNEL_SCHARR_OPERATOR };
            std::vector<float> kernelInv = { KERNEL_SCHARR_OPERATOR_INV };
            oper = disLaplaceOp<float>(std::move(kernel));
            operInv = disLaplaceOp<float>(std::move(kernelInv));
        }
        SchOpProcCfg(const SchOpProcCfg& opt) = default;
        SchOpProcCfg(SchOpProcCfg&& opt) = default;

        friend void swap(SchOpProcCfg& first, SchOpProcCfg& second) noexcept;

        SchOpProcCfg& operator = (const SchOpProcCfg& opt) {
            SchOpProcCfg tmp(opt);
            swap(*this, tmp);
            return *this;
        }
        SchOpProcCfg& operator = (SchOpProcCfg&& opt) noexcept {
            swap(*this, opt);
            return *this;
        }

        std::vector<float> calculate(float* ptr, int y, int x, int width, int height, int nc, int max_c) const {
            std::vector<float> Ox = oper.calculate(ptr, y, x, width, height, nc, max_c);
            std::vector<float> Oy = operInv.calculate(ptr, y, x, width, height, nc, max_c);

            std::vector<float> result(nc);
            float norm_copy = norm;

            std::transform(Ox.begin(), Ox.end(), Oy.begin(), 
                result.begin(),
                [norm_copy](float x, float y) {
                    return norm_copy * std::sqrt(x * x + y * y);
                });

            return result;
        }


        disLaplaceOp<float> oper;
        disLaplaceOp<float> operInv;

        float norm = 0.05f;
};

inline void swap(SchOpProcCfg& first, SchOpProcCfg& second) noexcept {
    using std::swap;
    swap(first.oper, second.oper);
    swap(first.operInv, second.operInv);
    swap(first.norm, second.norm);
}

}

using namespace recognizing_barcode;

GimpValueArray* recognizing_barcode_scharr_op_run   (GimpProcedure *procedure,
                                                    GimpImage *image,
                                                    GimpDrawable **drawables,
                                                    SchOpProcCfg &cfg);

GimpValueArray* recognizing_barcode_scharr_op	(GimpProcedure *procedure,
												GimpRunMode run_mode,
												GimpImage *image,
												GimpDrawable **drawables,
												GimpProcedureConfig *config,
												gpointer run_data);

#endif
