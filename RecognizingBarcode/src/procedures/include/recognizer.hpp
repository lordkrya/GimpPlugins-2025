#ifndef DEFENDER_RECOGNIZER
#define DEFENDER_RECOGNIZER

#include <vector>
#include <limits>
#include <string>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <map>
#include <functional>

namespace recognizing_barcode {

class Recognizer {
public:
    static inline const std::map<std::string, char> LEFT_PATTERNS_L = {
        {"0001101", '0'}, {"0011001", '1'}, {"0010011", '2'}, {"0111101", '3'},
        {"0100011", '4'}, {"0110001", '5'}, {"0101111", '6'}, {"0111011", '7'},
        {"0110111", '8'}, {"0001011", '9'}
    };
    
    // Система B (для первой группы цифр)
    static inline const std::map<std::string, char> LEFT_PATTERNS_G = {
        {"0100111", '0'}, {"0110011", '1'}, {"0011011", '2'}, {"0100001", '3'},
        {"0011101", '4'}, {"0111001", '5'}, {"0000101", '6'}, {"0010001", '7'},
        {"0001001", '8'}, {"0010111", '9'}
    };
    
    // Кодировки для правой половины (всегда система C)
    static inline const std::map<std::string, char> RIGHT_PATTERNS = {
        {"1110010", '0'}, {"1100110", '1'}, {"1101100", '2'}, {"1000010", '3'},
        {"1011100", '4'}, {"1001110", '5'}, {"1010000", '6'}, {"1000100", '7'},
        {"1001000", '8'}, {"1110100", '9'}
    };
    
    // Таблица для определения первой цифры по комбинации кодировок левой половины
    // Первые 6 цифр могут кодироваться комбинацией систем A и B
    // Комбинация представляет собой строку из 6 символов: 'A' или 'B'
    static inline const std::map<std::string, char> FIRST_DIGIT_ENCODING = {
        {"AAAAAA", '0'}, {"AABABB", '1'}, {"AABBAB", '2'}, {"AABBBA", '3'},
        {"ABAABB", '4'}, {"ABBAAB", '5'}, {"ABBBAA", '6'}, {"ABABAB", '7'},
        {"ABABBA", '8'}, {"ABBABA", '9'}
    };

    // Функция для декодирования одного 7-битного паттерна
    static bool decodePattern(const std::string& pattern, char& digit, char& encoding_system) {
        // Пробуем систему A
        auto it_a = LEFT_PATTERNS_L.find(pattern);
        if (it_a != LEFT_PATTERNS_L.end()) {
            digit = it_a->second;
            encoding_system = 'A';
            return true;
        }
        
        // Пробуем систему B
        auto it_b = LEFT_PATTERNS_G.find(pattern);
        if (it_b != LEFT_PATTERNS_G.end()) {
            digit = it_b->second;
            encoding_system = 'B';
            return true;
        }
        
        // Пробуем систему C (для правой половины)
        auto it_c = RIGHT_PATTERNS.find(pattern);
        if (it_c != RIGHT_PATTERNS.end()) {
            digit = it_c->second;
            encoding_system = 'C';
            return true;
        }
        
        return false;
    }

    // Основная функция декодирования цифр
    static std::string decodeEANDigits(const std::string& bit_sequence) {
        printf("\n=== DECODING NUMBERS EAN-13 ===\n");
        
        // Проверяем длину
        if (bit_sequence.length() != 95) {
            printf("Error: incorrect bit sequence length (%zu instead of 95)\n", 
                bit_sequence.length());
            return "";
        }
        
        std::string result;
        std::string encoding_combo; // Для определения первой цифры
        
        // 1. Декодируем левую половину (цифры 2-7, позиции 1-6 в штрихкоде)
        // Левая половина занимает биты 3-44 (7 бит × 6 цифр = 42 бита)
        printf("Decoding the left half (6 digits):\n");
        for (int i = 0; i < 6; i++) {
            std::string pattern = bit_sequence.substr(3 + i * 7, 7);
            char digit, system;
            
            if (decodePattern(pattern, digit, system)) {
                result += digit;
                encoding_combo += system;
                printf("  Pos %d: Pattern %s -> Digit %c (System %c)\n", 
                    i + 2, pattern.c_str(), digit, system);
            } else {
                printf("Mistake: the pattern could not be decoded %s (pos %d)\n", 
                    pattern.c_str(), i);
                return "";
            }
        }
        
        // 2. Определяем первую цифру по комбинации кодировок
        printf("\nDefinition of the first digit:\n");
        printf("Combination of coding systems: %s\n", encoding_combo.c_str());
        
        auto first_digit_it = FIRST_DIGIT_ENCODING.find(encoding_combo);
        if (first_digit_it != FIRST_DIGIT_ENCODING.end()) {
            char first_digit = first_digit_it->second;
            result = first_digit + result; // Вставляем первую цифру в начало
            printf("The first digit is defined as: %c\n", first_digit);
        } else {
            printf("Error: unknown combination of coding systems: %s\n", 
                encoding_combo.c_str());
            return "";
        }
        
        // 3. Декодируем правую половину (цифры 8-13, позиции 7-12 в штрихкоде)
        // Правая половина занимает биты 50-91 (7 бит × 6 цифр = 42 бита)
        printf("\nDecoding the right half (6 digits):\n");
        for (int i = 0; i < 6; i++) {
            std::string pattern = bit_sequence.substr(50 + i * 7, 7);
            char digit, system;
            
            if (decodePattern(pattern, digit, system)) {
                // Для правой половины должна быть система C
                if (system != 'C') {
                    printf("Warning: the right half should be in system C, but it turned out to be %c\n", system);
                    return "";
                }
                
                result += digit;
                printf("  Pos %d: pattern %s -> digit %c\n", 
                    i + 8, pattern.c_str(), digit);
            } else {
                printf("Mistake: the right pattern could not be decoded %s (pos %d)\n", 
                    pattern.c_str(), i);
                return "";
            }
        }
        
        printf("\nDecoded barcode: %s\n", result.c_str());
        
        // Форматированный вывод
        printf("\nFormatted result:\n");
        printf("Country: ");
        for (int i = 0; i < 3; i++) printf("%c", result[i]);
        printf("\n");
        
        printf("Manufacturer: ");
        for (int i = 3; i < 7; i++) printf("%c", result[i]);
        printf("\n");
        
        printf("Product: ");
        for (int i = 7; i < 12; i++) printf("%c", result[i]);
        printf("\n");
            
        return result;
    }

    // Функция для вычисления контрольной суммы
    static bool verifyChecksum(const std::string& ean13) {
        if (ean13.length() != 13) {
            return false;
        }
                
        int sum = 0;
        
        for (int i = 0; i < 12; i++) {
            int digit = ean13[i] - '0';
            int weight = (i % 2 == 0) ? 1 : 3; // Четные позиции ×1, нечетные ×3
            int weighted = digit * weight;
            sum += weighted;
        }
        
        int remainder = sum % 10;
        int checksum = (remainder == 0) ? 0 : (10 - remainder);
        int actual_checksum = ean13[12] - '0';
        
        printf("Calculated checksum: %d\n", checksum);
        printf("The actual checksum: %d\n", actual_checksum);
        
        return checksum == actual_checksum;
    }



    // Структура для хранения информации о полосе
    struct Run {
        char value;  // '0' или '1'
        size_t length; // длина полосы в пикселях
        size_t position; // начальная позиция
    };

    // Функция бинаризации с заданным порогом
    static std::string binarize(const std::vector<float>& pixels, float threshold) {
        std::string result;
        result.reserve(pixels.size());
        
        for (float pixel : pixels) {
            result += (pixel < threshold) ? '1' : '0';
        }
        
        return result;
    }


    // Функция для получения последовательностей (RLE - Run Length Encoding)
    static std::vector<Run> getRuns(const std::string& binary) {
        std::vector<Run> runs;
        
        if (binary.empty()) return runs;
        
        char current = binary[0];
        size_t start = 0;
        size_t length = 1;
        
        for (size_t i = 1; i < binary.length(); i++) {
            if (binary[i] == current) {
                length++;
            } else {
                runs.push_back({current, length, start});
                current = binary[i];
                start = i;
                length = 1;
            }
        }
        
        // Добавляем последнюю полосу
        runs.push_back({current, length, start});
        
        return runs;
    }

    // Функция для поиска стартового маркера в последовательностях
    static size_t findStartMarkerInRuns(const std::vector<Run>& runs, 
                                float& module_width, float tolerance = 0.5f) {
        // Ищем последовательность: черная-белая-черная (1-0-1)
        // Все три полосы должны иметь примерно одинаковую длину
        
        for (int i = 0; i < static_cast<int>(runs.size()) - 2; i++) {
            // Проверяем паттерн 1-0-1
            if (runs[i].value == '1' && runs[i+1].value == '0' && runs[i+2].value == '1') {
                float black1_len = static_cast<float>(runs[i].length);
                float white_len = static_cast<float>(runs[i+1].length);
                float black2_len = static_cast<float>(runs[i+2].length);
                
                // Вычисляем среднюю ширину (это и будет ширина модуля)
                float avg_len = (black1_len + white_len + black2_len) / 3.0f;
                
                // Проверяем, что все три длины примерно равны
                float max_diff = std::max({
                    std::abs(black1_len - avg_len),
                    std::abs(white_len - avg_len),
                    std::abs(black2_len - avg_len)
                });
                
                // Относительная разница должна быть небольшой
                float relative_diff = max_diff / avg_len;
                
                if (relative_diff < tolerance) {
                    module_width = avg_len;
                    
                    printf("The starting marker was found: stripes [%zu:%zu]=%c(len=%.1f), [%zu:%zu]=%c(len=%.1f), [%zu:%zu]=%c(len=%.1f)\n",
                        runs[i].position, runs[i].position + runs[i].length - 1, runs[i].value, black1_len,
                        runs[i+1].position, runs[i+1].position + runs[i+1].length - 1, runs[i+1].value, white_len,
                        runs[i+2].position, runs[i+2].position + runs[i+2].length - 1, runs[i+2].value, black2_len);
                    printf("Module width: %.2f, relative difference: %.3f\n", module_width, relative_diff);
                    
                    return i;
                }
            }
        }
        
        return std::numeric_limits<size_t>::max();
    }

    static void trimTrailingZerosFast(std::vector<Run>& runs) {
        if (runs.empty()) return;
        
        // Ищем последнюю '1' с конца
        auto it = runs.rbegin();
        while (it != runs.rend() && it->value == '0') {
            ++it;
        }
        
        // Если нашли '1', удаляем все нули после нее
        if (it != runs.rend()) {
            // Вычисляем индекс последней '1'
            size_t last_one_index = runs.rend() - it - 1;
            runs.erase(runs.begin() + last_one_index + 1, runs.end());
        } else {
            runs.clear();
        }
    }

    // Улучшенная функция для вычисления ошибки
    static float calculateCalibrationError(const std::vector<float>& pixels, float threshold, float& module_width, std::vector<Run>& runs) {
        // Бинаризуем
        std::string binary = binarize(pixels, threshold);
        
        // Получаем последовательности
        runs = getRuns(binary);

        // Ищем границу
        size_t i = findStartMarkerInRuns(runs, module_width, 0.25f);
        if (i == std::numeric_limits<size_t>::max()) {
            return std::numeric_limits<float>::max(); // Не нашли
        }
        runs.erase(runs.begin(), runs.begin() + i);
        trimTrailingZerosFast(runs);
        
        // Вычисляем ошибку как сумму квадратов относительных отклонений
        float error = 0;
        for (int j = 0; j < 3; j++) {
            float rel_diff = (runs[j].length - module_width) / module_width;
            error += rel_diff * rel_diff;
        }

        if (runs.size() > 3) {
            for (size_t j = runs.size() - 1; j >= runs.size() - 3; j--) {
                float rel_diff = (runs[j].length - module_width) / module_width;
                error += rel_diff * rel_diff;
            }
        } else {
            std::numeric_limits<float>::max();
        }
        
        // Добавляем штраф за слишком маленькую или большую ширину модуля
        // (в идеале ширина модуля должна быть больше 1 пикселя)
        float shift = std::max(static_cast<float>(pixels.size()) / (module_width * 95), (module_width * 95) / static_cast<float>(pixels.size())) - 1;
        if (shift > 0.1f) {
            error += shift / 5; // Большой штраф
        }
        
        printf("  threshold %.3f: error=%.4f, width=%.2f\n", 
                threshold, error, module_width);
        
        return error;
    }


    // Структура для хранения калибровочных параметров
    struct CalibrationParams {
        float threshold;
        float module_width;
    };

    // Улучшенная функция калибровки с поиском нескольких кандидатов
    static CalibrationParams autoCalibrate(const std::vector<float>& pixels, std::vector<Run>& resRuns) {
        printf("=== IMPROVED AUTOMATIC CALIBRATION ===\n");
        
        CalibrationParams best_params;
        float min_error = std::numeric_limits<float>::max();
        float module_width;
        std::vector<Run> runs;

        
        // Перебираем пороги
        for (float threshold = 0.75f; threshold >= 0.25f; threshold -= 0.025f) {
            float error = calculateCalibrationError(pixels, threshold, module_width, runs);
            
            if (error < min_error) {
                // Находим параметры для этого порога
                best_params.threshold = threshold;
                best_params.module_width = module_width;
                resRuns = std::move(runs);
                min_error = error;
            }
        }
        
        if (min_error == std::numeric_limits<float>::max()) {
            printf("Candidates for calibration could not be found\n");
            return CalibrationParams{0, 0};
        }

        printf("\nSelected parameters:\n");
        printf("  threshold: %.3f\n", best_params.threshold);
        printf("  Module width: %.2f pixels\n", best_params.module_width);
        
        return best_params;
    }


    // Функция для извлечения битовой последовательности
    static std::string extractBitSequence(const CalibrationParams& params,
                                const std::vector<Run>& runs) {
        printf("\n=== EXTRACTING A BIT SEQUENCE ===\n");
        
        // Подход 1: Использовать уже готовые Runs
        std::string bit_sequence;
        
        // EAN-13 состоит из 95 модулей:
        // - Стартовый маркер: 3 модуля
        // - Левая половина: 42 модуля (6 цифр × 7 модулей)
        // - Центральный маркер: 5 модулей
        // - Правая половина: 42 модуля
        // - Стоповый маркер: 3 модуля
        // Итого: 3 + 42 + 5 + 42 + 3 = 95 модулей
        
        // Проходим по runs, начиная со стартового маркера
        size_t module_count = 0;
        for (const Run& current_run: runs) {        
            // Каждый Run может содержать несколько модулей
            // Вычисляем сколько целых модулей помещается в эту полосу
            int modules_in_run = static_cast<int>(std::round(
                static_cast<float>(current_run.length) / params.module_width
            ));
            
            // Минимум 1 модуль
            modules_in_run = std::max(1, modules_in_run);
            
            // Добавляем биты (0 для белого, 1 для черного)
            char bit_value = current_run.value; // '0' или '1'
            for (int i = 0; i < modules_in_run; i++) {
                bit_sequence += bit_value;
                module_count++;
            }
        }

        printf("The bit sequence (%zu bit):\n", module_count);
        for (size_t i = 0; i < module_count; i++) {
            if (i % 10 == 0) printf("\n%3zu: ", i);
            printf("%c", bit_sequence[i]);
        }
        printf("\n");

        return bit_sequence;
    }

    // Вспомогательная функция для проверки маркеров
    static bool verifyEAN13Markers(const std::string& bit_sequence) {
        printf("\n=== CHECKING THE MARKERS EAN-13 ===\n");

        constexpr size_t TOTAL_MODULES = 95;
        if (bit_sequence.size() != TOTAL_MODULES) {
            printf("Error: extracted only %zu bit from %zu\n", bit_sequence.length(), TOTAL_MODULES);
            return false;
        }

        bool all_ok = true;
        
        // 1. Проверяем стартовый маркер (101)
        if (bit_sequence.substr(0, 3) != "101") {
            printf("ERROR: The starting marker should be '101', not '%c%c%c'\n",
                bit_sequence[0], bit_sequence[1], bit_sequence[2]);
            all_ok = false;
        } else {
            printf(" The starting marker: 101\n");
        }
        
        // 2. Проверяем центральный маркер (01010)
        if (bit_sequence.substr(45, 5) != "01010") {
            printf("ERROR: The center marker should be '01010', not '%c%c%c%c%c'\n",
                bit_sequence[45], bit_sequence[46], bit_sequence[47],
                bit_sequence[48], bit_sequence[49]);
            all_ok = false;
        } else {
            printf(" The center marker: 01010\n");
        }
        
        // 3. Проверяем стоповый маркер (101)
        if (bit_sequence.substr(92, 3) != "101") {
            printf("ERROR: The end marker should be '101', not '%c%c%c'\n",
                bit_sequence[92], bit_sequence[93], bit_sequence[94]);
            all_ok = false;
        } else {
            printf(" The end marker: 101\n");
        }
        
        return all_ok;
    }



    // Основная функция декодирования (после калибровки)
    static std::string decodeEAN13AfterCalibration(const CalibrationParams& params,
                                            const std::vector<Run>& runs) {
        
        // 1. Извлекаем битовую последовательность
        std::string bit_sequence = extractBitSequence(params, runs);
        
        if (bit_sequence.empty()) {
            printf("Couldn't extract the bit sequence\n");
            return "";
        }
        
        // 2. Проверяем маркеры
        if (!verifyEAN13Markers(bit_sequence)) {
            printf("Warning: The markers do not comply with the EAN-13 standard\n");
            return "";
        }
        
        // 3. Следующий шаг: Декодирование цифр
        std::string ean13 = decodeEANDigits(bit_sequence);
        
        printf("---\nresult: %s\n---\n", ean13.c_str());

        return ean13; // Пока возвращаем битовую последовательность
    }

    static std::string decodingLines(const std::vector<std::vector<float>>& lines) {
        std::map<std::string, int> votes;
        
        for (const auto& line: lines) {
            std::vector<Run> runs;
            std::string result = decodeEAN13AfterCalibration(autoCalibrate(line, runs), runs);

            // 4. Проверка контрольный суммы
            if (verifyChecksum(result)) {
                votes[result] += 3;
            } else {
                if (!result.empty()) votes[result]++;
            }
        }
        
        if (votes.empty()) return "";
        
        return std::max_element(votes.begin(), votes.end(),
            [](const auto& a, const auto& b) { return a.second < b.second; })->first;
    }

};

}

#endif
