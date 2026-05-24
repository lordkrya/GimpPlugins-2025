#ifndef CONNECTED_COMPONENTS_HPP
#define CONNECTED_COMPONENTS_HPP

#include <vector>
#include <algorithm>
#include <functional>

#include <utilities.hpp>

namespace recognizing_barcode {

class ConnectedComponents {
private:
    struct component {
        int start_x = std::numeric_limits<int>::max();
        int start_y = std::numeric_limits<int>::max();
        int end_x = std::numeric_limits<int>::min();
        int end_y = std::numeric_limits<int>::min();
        size_t count = 0;
    };
    // Матрица меток: 0 = фон, >0 = номер компонента
    std::vector<std::vector<unsigned int>> label_matrix;
    
    // Размеры компонентов: индекс = номер компонента, значение = размер
    std::vector<component> component_sizes;
    
    // Индекс самого большого компонента (1-based, 0 = нет компонентов)
    unsigned int largest_component_index;

public:
    ConnectedComponents() = default;
    ~ConnectedComponents() = default;
    ConnectedComponents(const ConnectedComponents& opt) = default;
    ConnectedComponents(ConnectedComponents&& opt) = default;

    friend void swap(ConnectedComponents& first, ConnectedComponents& second) noexcept {
        using std::swap;
        swap(first.label_matrix, second.label_matrix);
        swap(first.component_sizes, second.component_sizes);
        swap(first.largest_component_index, second.largest_component_index);
    }

    ConnectedComponents& operator=(const ConnectedComponents& opt) {
        ConnectedComponents tmp(opt);
        swap(*this, tmp);
        return *this;
    }
    ConnectedComponents& operator=(ConnectedComponents&& opt) noexcept {
        swap(*this, opt);
        return *this;
    }

    unsigned int getLargestIndex() const noexcept {
        return largest_component_index;
    }
    
    const component& getComponent(size_t ind) const {
        return component_sizes[ind];
    }

    std::pair<size_t, size_t> getComponentShift(size_t ind) const {
        size_t x = component_sizes[ind].start_x;
        size_t y = component_sizes[ind].start_y;
        return std::pair<size_t, size_t>(x, y);
    }
    
    // Основная функция для поиска связных компонент
    void findComponents(
        const std::vector<std::vector<unsigned int>>& input_matrix) {
        
        if (input_matrix.empty() || input_matrix[0].empty()) {
            largest_component_index = 0;
            return;
        }
        
        int height = static_cast<int>(input_matrix.size());
        int width = static_cast<int>(input_matrix[0].size());
        
        label_matrix.resize(height, std::vector<unsigned int>(width, 0));
        
        // Вектор для хранения размеров компонентов (индекс 0 не используется)
        component_sizes.push_back(component());
        component_sizes[0].end_y = height - 1;
        component_sizes[0].end_x = width - 1;
        
        unsigned int current_label = 0;
        
        // Поиск в ширину (BFS) для каждого непосещенного пикселя
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                
                // Пропускаем фон или уже помеченные пиксели
                if (input_matrix[y][x] == 0) {
                    component_sizes[0].count++;
                    continue;
                }

                if (label_matrix[y][x] != 0) {
                    continue;
                }
                
                // Начинаем новый компонент
                current_label++;
                component component_size = {};
                
                std::function<bool(int,int)> check = [&input_matrix, this](int y, int x){
                    return input_matrix[y][x] != 0 && this->label_matrix[y][x] == 0;
                };

                std::function<void(int,int)> pass = [this, &component_size, current_label](int y, int x){
                    component_size.count++;

                    component_size.start_y = std::min(component_size.start_y, y);
                    component_size.start_x = std::min(component_size.start_x, x);
                    component_size.end_y = std::max(component_size.end_y, y);
                    component_size.end_x = std::max(component_size.end_x, x);

                    this->label_matrix[y][x] = current_label;
                };

                Utilities::matrixBFS(y, x, height, width, pass, check);
                
                // Сохраняем размер компонента
                component_sizes.push_back(component_size);
            }
        }
        
        // Находим самый большой компонент
        size_t largest_component_size = 0;
        largest_component_index = 0;
        
        for (unsigned int i = 1; i <= current_label; ++i) {
            if (component_sizes[i].count > largest_component_size) {
                largest_component_size = component_sizes[i].count;
                largest_component_index = i;
            }
        }
    }

    
    void printConnectedComponents() const {
        if (label_matrix.empty() || largest_component_index == 0) {
            printf("Empty label matrix\n");
            return;
        }
        
        size_t height = label_matrix.size();
        size_t width = label_matrix[0].size();
        
        printf("\n=== CONNECTED COMPONENTS ANALYSIS ===\n");
        printf("Matrix size: %zux%zu\n", height, width);
        printf("Total components: %zu\n", component_sizes.size() - 1); // минус нулевой элемент
        printf("Largest component index: %u\n", largest_component_index);
        
        // Выводим матрицу меток
        printf("\nLabel Matrix (0 = background):\n");
        printf("   ");
        for (size_t x = 0; x < width; ++x) {
            printf("%2zu ", x);
        }
        printf("\n");
        
        for (size_t y = 0; y < height; ++y) {
            printf("%2zu:", y);
            for (size_t x = 0; x < width; ++x) {
                if (label_matrix[y][x] == 0) {
                    printf(" . ");
                } else {
                    // Для компактности используем буквы для меток > 9
                    unsigned int label = label_matrix[y][x];
                    if (label <= 9) {
                        printf(" %1u ", label);
                    } else if (label <= 35) { // A-Z
                        printf(" %c ", 'A' + (label - 10));
                    } else {
                        printf(" * "); // для очень больших номеров
                    }
                }
            }
            printf("\n");
        }
        
        // Выводим статистику по компонентам
        printf("\nComponent Statistics:\n");
        printf("Index | Size | Largest | Start | End   \n");
        printf("------|------|---------|-------|-------\n");
        
        for (size_t i = 0; i < component_sizes.size(); ++i) {
            bool is_largest = (static_cast<unsigned int>(i) == largest_component_index);
            printf("%5zu | %4zu | %s | %2dx%2d | %2dx%2d\n",
                i, 
                component_sizes[i].count,
                is_largest ? "  YES  " : "   no  ",
                component_sizes[i].start_x, component_sizes[i].start_y,
                component_sizes[i].end_x, component_sizes[i].end_y
            );
        }
    }

    std::vector<std::vector<unsigned int>> extractComponentMatrix(unsigned int component_index) const {
        std::vector<std::vector<unsigned int>> result;
        
        if (component_index >= component_sizes.size()) {
            return result; // пустая матрица
        }
        
        const component& comp = component_sizes[component_index];
        
        // Проверяем, что компонент существует (не фон)
        if (comp.count == 0) {
            return result;
        }
        
        // Вычисляем размеры матрицы компонента
        int height = comp.end_y - comp.start_y + 1;
        int width = comp.end_x - comp.start_x + 1;
        
        // Инициализируем матрицу нулями
        result.resize(height, std::vector<unsigned int>(width, 0));
        
        // Заполняем матрицу значениями из label_matrix
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int global_y = comp.start_y + y;
                int global_x = comp.start_x + x;
                
                // Если пиксель принадлежит данному компоненту, ставим 1, иначе 0
                if (label_matrix[global_y][global_x] == component_index) {
                    result[y][x] = 1;
                }
            }
        }
        
        return result;
    }
};

}

#endif
