#ifndef DEFENDER_PHOTOCONTRAST_UTILITIES
#define DEFENDER_PHOTOCONTRAST_UTILITIES

#include <libgimp/gimp.h>
#include <libgimp/gimpui.h>

#include <vector>
#include <queue>
#include <algorithm>
#include <functional>


namespace recognizing_barcode {

class Utilities {
private:

    static bool isValidPosition(int y, int x, int height, int width) {
        return y >= 0 && y < height && x >= 0 && x < width;
    }

public:
    static void matrixBFS(int y, int x, int height, int width, std::function<void(int, int)> pass, std::function<bool(int, int)> check) {
        
        static const std::vector<std::pair<int, int>> directions = {
            {0, -1}, {0, 1}, {-1, 0}, {1, 0}
        };

        // Очередь для BFS
        std::queue<std::pair<int, int>> queue;
        queue.push({y, x});
        pass(y, x);

        // Обход компонента
        while (!queue.empty()) {
            auto [current_y, current_x] = queue.front();
            queue.pop();
            
            // Проверяем всех 4-х соседей
            for (const auto& [dy, dx]: directions) {
                int ny = current_y + dy;
                int nx = current_x + dx;
                
                // Проверяем границы
                if (!isValidPosition(ny, nx, height, width)) {
                    continue;
                }
                
                // Если соседний пиксель - часть компонента и еще не посещен
                if (check(ny, nx)) {
                    pass(ny, nx);
                    queue.push({ny, nx});
                }
            }
        }
    }
};

}

#endif
