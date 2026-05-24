#ifndef DEFENDER_RECOGNIZINGBARCODE_CONTRAST_MATRIX_ANALYZER
#define DEFENDER_RECOGNIZINGBARCODE_CONTRAST_MATRIX_ANALYZER

#include <vector>
#include <cmath>
#include <stdexcept>
#include <algorithm>
#include <array>

#include <libgimp/gimp.h>
#include <libgimp/gimpui.h>

#include "connectedComponents.hpp"
#include "genRectangle.hpp"
#include "genVector.hpp"
#include "main.hpp"

#define KERNEL_GROUP    1, 2, 3, \
                        4, 0, 4, \
                        3, 2, 1

namespace recognizing_barcode {

struct ContrastMatrixAnalyzerCfg {
public:
    ~ContrastMatrixAnalyzerCfg() = default;
    ContrastMatrixAnalyzerCfg() = default;
    ContrastMatrixAnalyzerCfg(const ContrastMatrixAnalyzerCfg& opt) = default;
    ContrastMatrixAnalyzerCfg(ContrastMatrixAnalyzerCfg&& opt) = default;

    friend void swap(ContrastMatrixAnalyzerCfg& first, ContrastMatrixAnalyzerCfg& second) noexcept;

    ContrastMatrixAnalyzerCfg& operator=(const ContrastMatrixAnalyzerCfg& opt) {
        ContrastMatrixAnalyzerCfg tmp(opt);
        swap(*this, tmp);
        return *this;
    }
    ContrastMatrixAnalyzerCfg& operator=(ContrastMatrixAnalyzerCfg&& opt) noexcept {
        swap(*this, opt);
        return *this;
    }

    // Параметры анализа
    float pixel_threshold = 0.2f;      // Порог для отдельного пикселя (0-1)
    unsigned int min_contrast_pixels = 10;       // Минимальное количество контрастных пикселей в области
    size_t region_size = 10;              // Размер области (квадрата) в пикселях

    bool log = true;
    bool draw = true;

private: 
    std::vector<unsigned int> index_matrix = { KERNEL_GROUP };

    size_t group_threshold = 4;
public:

    void printMatrixToConsole(const std::vector<std::vector<unsigned int>>& matrix) const {
        if (matrix.empty()) {
            printf("Empty matrix\n");
            return;
        }
        
        printf("\n=== CONTRAST REGION MATRIX ===\n");
        printf("Matrix size: %zux%zu\n", matrix.size(), matrix[0].size());
        printf("Region size: %zux%zu pixels\n", region_size, region_size);
        printf("Threshold: %.2f\n", pixel_threshold);
        printf("Min contrast pixels: %u\n", min_contrast_pixels);
        printf("\n");
        
        for (size_t y = 0; y < matrix.size(); y++) {
            for (size_t x = 0; x < matrix[y].size(); x++) {
                printf("%c ", matrix[y][x] ? 'X' : '.');
            }
            printf("\n");
        }
    }

    std::vector<std::vector<unsigned int>> analyzeRegions(float* ptr, size_t width, size_t height, int nc, int max_c) const {
    
        // Рассчитываем размеры результирующей матрицы
        size_t matrix_height = height / region_size;
        size_t matrix_width = width / region_size;
        
        // Инициализируем матрицу нулями
        std::vector<std::vector<unsigned int>> contrast_matrix(matrix_height, 
                                                    std::vector<unsigned int>(matrix_width, 0));
        
        // Анализируем каждую область
        for (size_t region_y = 0; region_y < matrix_height; region_y++) {
            for (size_t region_x = 0; region_x < matrix_width; region_x++) {
                
                size_t start_y = region_y * region_size;
                size_t start_x = region_x * region_size;
                size_t end_y = start_y + region_size;
                size_t end_x = start_x + region_size;
                
                unsigned int contrast_pixel_count = 0;
                
                // Анализируем пиксели в текущей области
                for (size_t y = start_y; y < end_y; y++) {
                    for (size_t x = start_x; x < end_x; x++) {
                        
                        // Получаем значение пикселя (предполагаем grayscale)
                        size_t index = (y * width + x) * max_c;
                        float pixel_value = ptr[index]; // Берем первый канал
                        
                        // Проверяем порог
                        if (pixel_value >= pixel_threshold) {
                            contrast_pixel_count++;
                        }
                    }
                }
                
                // Записываем результат в матрицу
                contrast_matrix[region_y][region_x] = (contrast_pixel_count >= min_contrast_pixels) ? contrast_pixel_count : 0;
            }
        }
        
        return contrast_matrix;
    }

    std::vector<std::vector<unsigned int>> analyzeGroups(
        const std::vector<std::vector<unsigned int>>& input_matrix) const {

        int height = input_matrix.size();
        int width = input_matrix[0].size();

        std::array<unsigned int, 9> counter;

        std::vector<std::vector<unsigned int>> result(height, 
            std::vector<unsigned int>(width, 0));

        // Проходим по всем элементам матрицы
        for (int y = 1; y < height - 1; ++y) {
            for (int x = 1; x < width - 1; ++x) {
  
                counter = {0};
                
                // Анализируем окрестность 3x3
                for (int dy = -1; dy <= 1; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        size_t ny = y + dy;
                        size_t nx = x + dx;
                        
                        // Если значение не ноль
                        if (input_matrix[ny][nx]) {
                            
                            // Получаем индекс из индексной матрицы
                            // Преобразуем относительные координаты в индекс матрицы 3x3
                            size_t matrix_index = (dy + 1) * 3 + (dx + 1);
                            
                            // Индекс для счетчика
                            unsigned int counter_index = index_matrix[matrix_index];
                            
                            // Увеличиваем соответствующий счетчик
                            if (counter_index < 9) {
                                counter[counter_index]++;
                            }
                        }

                    }
                }

                size_t non_zero_count = std::count_if(counter.begin(), counter.end(), 
                                     [](unsigned int val) { return val != 0; });
                
                result[y][x] = (non_zero_count >= group_threshold) ? non_zero_count : 0;
            }
        }
        
        return result;
    }
};

inline void swap(ContrastMatrixAnalyzerCfg& first, ContrastMatrixAnalyzerCfg& second) noexcept {
    using std::swap;
    swap(first.pixel_threshold, second.pixel_threshold);
    swap(first.min_contrast_pixels, second.min_contrast_pixels);
    swap(first.region_size, second.region_size);
    swap(first.log, second.log);
    swap(first.draw, second.draw);
}

}

using namespace recognizing_barcode;

GimpValueArray* recognizing_barcode_contrast_matrix_analyzer_run(
    GimpProcedure* procedure,
    GimpImage* image,
    GimpDrawable** drawables,
    ContrastMatrixAnalyzerCfg& cfg,
    GenRectangle& rect);

GimpValueArray* recognizing_barcode_contrast_matrix_analyzer(
    GimpProcedure* procedure,
    GimpRunMode run_mode,
    GimpImage* image,
    GimpDrawable** drawables,
    GimpProcedureConfig* config,
    gpointer run_data);

#endif