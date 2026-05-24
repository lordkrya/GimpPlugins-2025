#ifndef DEFENDER_RECOGNIZINGBARCODE_CONTRAST_GEN_VECTOR
#define DEFENDER_RECOGNIZINGBARCODE_CONTRAST_GEN_VECTOR

#include <vector>
#include <utility>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace recognizing_barcode {

class GenVector {
public:
    float x_;
    float y_;

public:
    // Конструкторы
    GenVector() : x_(0.0f), y_(0.0f) {}
    GenVector(float x, float y) : x_(x), y_(y) {}
    ~GenVector() = default;
    GenVector(const GenVector& opt) = default;
    GenVector(GenVector&& opt) = default;

    // Конструктор из граничных точек
    explicit GenVector(const std::vector<int>& border_points) {
        auto [k, b] = linearRegression(border_points);
        updateFromCoefficients(k);
    }

    friend void swap(GenVector& first, GenVector& second) noexcept {
        using std::swap;
        swap(first.x_, second.x_);
        swap(first.y_, second.y_);
    }

    GenVector& operator=(const GenVector& opt) {
        GenVector tmp(opt);
        swap(*this, tmp);
        return *this;
    }
    
    GenVector& operator=(GenVector&& opt) noexcept {
        swap(*this, opt);
        return *this;
    }

    // Геттеры
    float x() const { return x_; }
    float y() const { return y_; }

    // Метод линейной регрессии (статический)
    static std::pair<float, float> linearRegression(const std::vector<int>& border_points) {
        if (border_points.size() < 2) {
            throw std::runtime_error("Need at least 2 points for linear regression");
        }

        size_t n = static_cast<float>(border_points.size());
        
        // Создаем пары (x, y), где x = индекс строки, y = позиция границы
        float Sx = 0.0f, Sy = 0.0f, Sxx = 0.0f, Sxy = 0.0f;
        
        for (size_t i = 1; i <= n; i++) {
            float x = static_cast<float>(border_points[n - i]);
            float y = static_cast<float>(i);
            
            Sx += x;
            Sy += y;
            Sxx += x * x;
            Sxy += x * y;
        }

        // Вычисляем коэффициенты y = k*x + b
        float denominator = n * Sxx - Sx * Sx;
        
        if (std::abs(denominator) < 1e-10f) {
            // Все точки на вертикальной линии
            return std::make_pair(std::numeric_limits<float>::infinity(), Sy / n);
        }

        float k = (n * Sxy - Sx * Sy) / denominator;
        float b = (Sy - k * Sx) / n;

        return std::make_pair(k, b);
    }

    // Обновление вектора из коэффициентов k
    // Приоритет 1, 2 Квадрант
    void updateFromCoefficients(float k) {
        if (k == std::numeric_limits<float>::infinity()) {
            x_ = 0;
            y_ = 1;
            return;
        }

        if (k >= 0) {
            x_ = 1.0f;
            y_ = k * 2;
        } else {
            x_ = -1.0f;
            y_ = -k * 2;
        }
        
        normalize();
    }

    // Нормализация вектора
    void normalize() {
        float length = std::sqrt(x_ * x_ + y_ * y_);
        
        if (length > 1e-10f) {
            x_ /= length;
            y_ /= length;
        } else {
            x_ = 1.0f;
            y_ = 0.0f;
        }
    }

    // Получение коэффициентов k
    float getCoefficient() const {
        // Если вектор нормированный, k = y/x
        if (std::abs(x_) > 1e-10f) {
            float k = y_ / x_;
            return k;
        } else {
            return std::numeric_limits<float>::infinity();
        }
    }

    float length() const {
        return std::sqrt(x_ * x_ + y_ * y_);
    }

    // Сложение векторов
    GenVector operator+(const GenVector& other) const {
        return GenVector(x_ + other.x_, y_ + other.y_);
    }

    // Скалярное происзведение
    float operator*(const GenVector& other) const {
        return x_*other.x_ + y_*other.y_;
    }

    GenVector& operator+=(const GenVector& other) {
        x_ += other.x_;
        y_ += other.y_;
        return *this;
    }

    // Получение ортогонального вектора (перпендикулярного)
    // Приоритет 1 и 4 квадрантам (смотрит вправо)
    GenVector orthogonal() const {
        // Для вектора (x, y) ортогональный (y, -x) повернут на 90° против часовой
        
        float ortho_x = y_;
        float ortho_y = -x_;
        
        // Если получившийся вектор смотрит влево (x < 0), разворачиваем
        if (ortho_x < 0.0f) {
            ortho_x = -ortho_x;
            ortho_y = -ortho_y;
        }
        
        GenVector result(ortho_x, ortho_y);
        result.normalize();
        return result;
    }

    // Угол наклона в радианах
    float angle() const {
        return std::atan2(y_, x_);
    }

    // Угол наклона в градусах
    float angleDegrees() const {
        return angle() * 180.0f / M_PI;
    }

    void printDebug(const std::string& name = "Vector") const {
        // Вычисляем угол в градусах
        float angle_rad = angle();
        float angle_deg = angle_rad * 180.0f / M_PI;
        
        // Вычисляем k (y = kx + b)
        float k_value = getCoefficient();
        
        // Вычисляем длину вектора
        float length = std::sqrt(x_ * x_ + y_ * y_);
        
        printf("\n=== %s DEBUG INFO ===\n", name.c_str());
        printf("Components: x = %f, y = %f\n", x_, y_);
        printf("Length:     %f\n", length);
        printf("Angle:      %f d (%f rad)\n", angle_deg, angle_rad);
        printf("Slope (k):  %f", k_value);
        
        // Особые случаи для k
        if (std::abs(k_value) > 1e6f) {
            printf(" (vertical line)");
        } else if (std::abs(k_value) < 1e-6f) {
            printf(" (horizontal line)");
        }
        printf("\n");
        
        // Квадрант
        printf("Quadrant:   ");
        if (x_ > 0 && y_ > 0) printf("I (top-right)");
        else if (x_ < 0 && y_ > 0) printf("II (top-left)");
        else if (x_ < 0 && y_ < 0) printf("III (bottom-left)");
        else if (x_ > 0 && y_ < 0) printf("IV (bottom-right)");
        else if (std::abs(x_) < 1e-6f && std::abs(y_) > 1e-6f) printf("Vertical axis");
        else if (std::abs(y_) < 1e-6f && std::abs(x_) > 1e-6f) printf("Horizontal axis");
        else printf("undefined");
        printf("\n");
        
        // Ортогональный вектор
        GenVector ortho = orthogonal();
        printf("Orthogonal: (%f, %f)  angle: %f d\n", 
               ortho.x(), ortho.y(), ortho.angleDegrees());
        
        printf("=== END DEBUG ===\n");
    }
};

}

#endif