#ifndef DEFENDER_GEN_RECTANGLE
#define DEFENDER_GEN_RECTANGLE

#include <vector>
#include <algorithm>
#include <limits>

namespace recognizing_barcode {

class GenRectangle {
public:
    struct point {
        float x = 0;
        float y = 0;
    };

    ~GenRectangle() = default;
    GenRectangle() = default;
    GenRectangle(const GenRectangle& opt) = default;
    GenRectangle(GenRectangle&& opt) = default;

    GenRectangle(std::pair<float, float> p1_, std::pair<float, float> p2_, std::pair<float, float> p3_, std::pair<float, float> p4_) {
        p1.x = p1_.first;
        p1.y = p1_.second;
        p2.x = p2_.first;
        p2.y = p2_.second;
        p3.x = p3_.first;
        p3.y = p3_.second;
        p4.x = p4_.first;
        p4.y = p4_.second;
    }
    point p1 = {};
    point p2 = {};
    point p3 = {};
    point p4 = {};

    friend void swap(GenRectangle& first, GenRectangle& second) noexcept {
        using std::swap;
        swap(first.p1, second.p1);
        swap(first.p2, second.p2);
        swap(first.p3, second.p3);
        swap(first.p4, second.p4);
    }

    GenRectangle& operator=(const GenRectangle& opt) {
        GenRectangle tmp(opt);
        swap(*this, tmp);
        return *this;
    }
    
    GenRectangle& operator=(GenRectangle&& opt) noexcept {
        swap(*this, opt);
        return *this;
    }

    // Поиск границ матрицы
    static std::pair<std::vector<int>, std::vector<int>>
        extractBorders(const std::vector<std::vector<unsigned int>>& matrix) {
        
        std::pair<std::vector<int>, std::vector<int>> borders;
        
        if (matrix.empty()) {
            return borders;
        }
        
        size_t height = matrix.size();
        size_t width = matrix[0].size();
        
        borders.first.resize(height, 0);
        borders.second.resize(height, 0);
        
        for (size_t y = 0; y < height; ++y) {
            const auto& row = matrix[y];
            
            unsigned int left = std::numeric_limits<unsigned int>::max();
            unsigned int right = 0;
            bool found_any = false;
            
            // Один проход по строке
            for (size_t x = 0; x < width; ++x) {
                if (row[x] != 0) {
                    found_any = true;
                    if (x < left) left = static_cast<unsigned int>(x);
                    right = static_cast<unsigned int>(x);
                }
            }
            
            if (found_any) {
                borders.first[y] = left;
                borders.second[y] = right;
            } else {
                // Если в строке нет '1', помечаем специальными значениями
                borders.first[y] = std::numeric_limits<int>::max();
                borders.second[y] = std::numeric_limits<int>::max();
            }
        }
        
        return borders;
    }

    // Метод для обрезки матрицы по вертикали (OY)
    static size_t cuttingOY(
        std::vector<std::vector<unsigned int>>& matrix,
        float threshold,
        float max_gap,
        bool withCond = true) {
        
        if (matrix.empty()) return 0;
        
        size_t height = matrix.size();
        size_t width = matrix[0].size();
        size_t top_cut = 0;
        size_t bottom_cut = 0;

        if (withCond) {
            unsigned int pxs_threshold = threshold * static_cast<float>(width);
            unsigned int pxs_max_gap = max_gap * static_cast<float>(width);
            
            // Вспомогательная функция для проверки строки
            auto shouldRemoveRow = [width, pxs_threshold, pxs_max_gap]
                (const std::vector<unsigned int>& row) -> bool {
                
                // Условие 1: количество '1' меньше порога
                size_t ones_count = 0;
                for (const auto& val: row) { if (val != 0) ones_count++; }
                if (ones_count < pxs_threshold) return true;
                
                // Условие 2: проверка на большие пробелы между единицами
                unsigned int current_gap = 0;
                bool found_one = false;
                
                for (const auto& val: row) {
                    if (val != 0) {
                        // Если нашли единицу после слишком большого пробела
                        if (found_one && current_gap > pxs_max_gap)
                            return true;
                        found_one = true;
                        current_gap = 0;
                    } else {
                        if (found_one)
                            current_gap++;
                    }
                }
                return false;
            };
            
            // Обрезка сверху
            for (size_t y = 0; y < height; ++y) {
                if (shouldRemoveRow(matrix[y])) {
                    top_cut++;
                } else { break; }
            }
            
            // Обрезка снизу
            for (size_t y = height; y > top_cut; ) {
                y--;
                if (shouldRemoveRow(matrix[y])) {
                    bottom_cut++;
                } else { break; }
            }
        } else {
            top_cut = threshold * static_cast<float>(height);
            bottom_cut = max_gap * static_cast<float>(height);
        }
        
        // Удаляем строки
        if (top_cut > 0 || bottom_cut > 0) {
            size_t new_height = height - top_cut - bottom_cut;
            
            if (new_height > 0) {
                // Создаем новую матрицу с обрезанными строками
                std::vector<std::vector<unsigned int>> new_matrix;
                new_matrix.reserve(new_height);
                
                for (size_t y = top_cut; y < height - bottom_cut; y++) {
                    new_matrix.push_back(std::move(matrix[y]));
                }
                
                // Заменяем исходную матрицу
                matrix = std::move(new_matrix);
            } else {
                // Все строки удалены - очищаем матрицу
                matrix.clear();
            }
        }
        return top_cut;
    }
};

}

#endif
