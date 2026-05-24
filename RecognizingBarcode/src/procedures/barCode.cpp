#include "barCode.hpp"

using namespace recognizing_barcode;


barCodeCfg recognizing_barcode_bar_code_ui(GimpRunMode run_mode) {
    barCodeCfg config = {};
    
    if (run_mode == GIMP_RUN_INTERACTIVE) {
        GtkWidget* dialog;
        GtkWidget* box;
        GtkWidget* label;
        GtkWidget* threshold_spin;
        GtkWidget* min_pixels_spin;
        GtkWidget* region_size_spin;
        GtkWidget* diagonal_check;
        GtkWidget* drawable_check;
        GtkWidget* lines_pixels_spin;
        GdkGeometry geometry;
        gint response;

        gimp_ui_init(PLUG_IN_UI_BAR_CODE);
        
        // Создаем диалог
        dialog = gimp_dialog_new("Photo Contrast - Matrix Analyzer",
            PLUG_IN_UI_BAR_CODE,
            NULL, GTK_DIALOG_USE_HEADER_BAR,
            gimp_standard_help_func, NULL,

            "_Cancel", GTK_RESPONSE_CANCEL,
            "_Analyze", GTK_RESPONSE_OK,

            NULL);
        
        // Устанавливаем ограничения на размер окна
        geometry.min_aspect = 0.3;
        geometry.max_aspect = 0.8;
        gtk_window_set_geometry_hints(GTK_WINDOW(dialog), NULL, &geometry, GDK_HINT_ASPECT);

        // Создаем основной контейнер
        box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
        gtk_container_set_border_width(GTK_CONTAINER(box), 12);
        gtk_container_add(GTK_CONTAINER(gtk_dialog_get_content_area(GTK_DIALOG(dialog))), box);
        gtk_widget_show(box);

        // Добавляем описание
        label = gtk_label_new("Bar code recognizer parameters:");
        gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        // Поле для порога пикселя
        GtkWidget* threshold_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), threshold_box, FALSE, FALSE, 1);
        gtk_widget_show(threshold_box);

        label = gtk_label_new("Pixel Threshold (0-1):");
        gtk_box_pack_start(GTK_BOX(threshold_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        threshold_spin = gtk_spin_button_new_with_range(0.01, 1.00, 0.01);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(threshold_spin), 0.2);
        gtk_box_pack_start(GTK_BOX(threshold_box), threshold_spin, FALSE, FALSE, 1);
        gtk_widget_show(threshold_spin);

        // Поле для минимального количества пикселей
        GtkWidget* min_pixels_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), min_pixels_box, FALSE, FALSE, 1);
        gtk_widget_show(min_pixels_box);

        label = gtk_label_new("Min Contrast Pixels:");
        gtk_box_pack_start(GTK_BOX(min_pixels_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        min_pixels_spin = gtk_spin_button_new_with_range(1, 1000, 1);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(min_pixels_spin), 10);
        gtk_box_pack_start(GTK_BOX(min_pixels_box), min_pixels_spin, FALSE, FALSE, 1);
        gtk_widget_show(min_pixels_spin);

        // Поле для размера области
        GtkWidget* region_size_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), region_size_box, FALSE, FALSE, 1);
        gtk_widget_show(region_size_box);

        label = gtk_label_new("Region Size (pixels):");
        gtk_box_pack_start(GTK_BOX(region_size_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        region_size_spin = gtk_spin_button_new_with_range(5, 100, 1);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(region_size_spin), 10);
        gtk_box_pack_start(GTK_BOX(region_size_box), region_size_spin, FALSE, FALSE, 1);
        gtk_widget_show(region_size_spin);

        // Флажок для отладки
        GtkWidget *diagonal_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), diagonal_box, FALSE, FALSE, 1);
        gtk_widget_show(diagonal_box);

        diagonal_check = gtk_check_button_new_with_label("Debugging information");
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(diagonal_check), TRUE);
        gtk_box_pack_start(GTK_BOX(diagonal_box), diagonal_check, FALSE, FALSE, 1);
        gtk_widget_show(diagonal_check);

        // Флаг для отрисовки
        drawable_check = gtk_check_button_new_with_label("Drawing a rectangle");
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(drawable_check), TRUE);
        gtk_box_pack_start(GTK_BOX(diagonal_box), drawable_check, FALSE, FALSE, 1);
        gtk_widget_show(drawable_check);

        // Информационное сообщение
        label = gtk_label_new("Results will be printed to console and drown (stdout)");
        gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        // Выбор количества прямых
        GtkWidget* lines_pixels_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), lines_pixels_box, FALSE, FALSE, 1);
        gtk_widget_show(lines_pixels_box);

        label = gtk_label_new("Count of Lines:");
        gtk_box_pack_start(GTK_BOX(lines_pixels_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        lines_pixels_spin = gtk_spin_button_new_with_range(1, 100, 1);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(lines_pixels_spin), 10);
        gtk_box_pack_start(GTK_BOX(lines_pixels_box), lines_pixels_spin, FALSE, FALSE, 1);
        gtk_widget_show(lines_pixels_spin);

        // Запускаем диалог
        gtk_widget_show(dialog);
        
        response = gimp_dialog_run(GIMP_DIALOG(dialog));
        
        if (response == GTK_RESPONSE_OK) {
            // Получаем значения из UI
            config.pixel_threshold = static_cast<float>(gtk_spin_button_get_value(GTK_SPIN_BUTTON(threshold_spin)));
            config.min_contrast_pixels = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(min_pixels_spin));
            config.region_size = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(region_size_spin));
            config.log = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(diagonal_check));
            config.draw = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(drawable_check));
        }
        else {
            gtk_widget_destroy(dialog);
            throw std::runtime_error("Error in the UI");
        }

        gtk_widget_destroy(dialog);
    }
    
    return config;
}


void drawLineOnLayer(GimpDrawable* drawable, 
                     const GenRectangle::point& first, 
                     const GenRectangle::point& second) {
    
    if (!drawable) return;
    
    // Устанавливаем цвет и толщину линии
    GeglColor* color = gegl_color_new("white");
    gimp_context_set_foreground(color);
    
    // Создаем массив точек для линии (2 точки)
    const gdouble points[4] = {
        static_cast<gdouble>(first.x),
        static_cast<gdouble>(first.y),
        static_cast<gdouble>(second.x), 
        static_cast<gdouble>(second.y)
    };
    
    // Рисуем линию
    gimp_paintbrush_default(drawable,
        4,                // количество точек
        points);          // массив координат [x1, y1, x2, y2]

    g_object_unref(color);
}


std::vector<std::vector<float>> getStrips(
    GimpDrawable* original_drawable,
    const GenRectangle& rect,
    size_t num_strips,
    GimpDrawable* contrast_drawable = nullptr,
    bool draw = false) {
    
    std::vector<std::vector<float>> strips;
    // Получаем размеры drawable
    gint x, y, width, height;
    if (!gimp_drawable_mask_intersect(original_drawable, &x, &y, &width, &height)) {
        return strips;
    }
    
    // Получаем буфер пикселей
    GeglBuffer* buffer = gimp_drawable_get_buffer(original_drawable);
    
    // Формат для чтения (grayscale)
    const Babl* format = babl_format("Y' float");
    //const gint nc = babl_format_get_n_components(format);
    
    strips.reserve(num_strips);
    
    // Для каждой полосы
    for (size_t i = 0; i < num_strips; i++) {
        // Параметр t от 0 до 1 вдоль вертикали
        float t = static_cast<float>(i) / (num_strips - 1);
        
        // Точки на левой и правой гранях для данной полосы
        GenRectangle::point left_point;
        left_point.x = rect.p1.x + t * (rect.p2.x - rect.p1.x);
        left_point.y = rect.p1.y + t * (rect.p2.y - rect.p1.y);
        
        GenRectangle::point right_point;
        right_point.x = rect.p4.x + t * (rect.p3.x - rect.p4.x);
        right_point.y = rect.p4.y + t * (rect.p3.y - rect.p4.y);
        
        // Длина полосы (расстояние между точками)
        float strip_length = std::sqrt(
            std::pow(right_point.x - left_point.x, 2) + 
            std::pow(right_point.y - left_point.y, 2));
        
        // Определяем количество семплов вдоль полосы
        size_t num_samples = static_cast<size_t>(strip_length);
        if (num_samples <= 1) {
            strips.push_back({});
        }
        
        std::vector<float> strip_samples;
        strip_samples.reserve(num_samples);
        
        if (contrast_drawable && draw)
            drawLineOnLayer(contrast_drawable, left_point, right_point);

        // Берем семплы вдоль полосы
        for (size_t j = 0; j < num_samples; j++) {
            float s = static_cast<float>(j) / (num_samples - 1);
            
            // Точка на полосе
            float sample_x = left_point.x + s * (right_point.x - left_point.x);
            float sample_y = left_point.y + s * (right_point.y - left_point.y);
            
            // Можно ограничить координаты внутри изображения
            // int ix = CLAMP(static_cast<int>(sample_x), 0, width - 1);
            // int iy = CLAMP(static_cast<int>(sample_y), 0, height - 1);
            
            // Читаем значение пикселя
            float pixel_value;
            gegl_buffer_sample(buffer, 
                sample_x + static_cast<gdouble>(x), 
                sample_y + static_cast<gdouble>(y), 
                NULL, &pixel_value, format, 
                GEGL_SAMPLER_NEAREST, GEGL_ABYSS_NONE);
            
            strip_samples.push_back(pixel_value);
        }
        
        strips.push_back(std::move(strip_samples));
    }

    if (contrast_drawable && draw) 
        gimp_drawable_update(contrast_drawable, 0, 0, width, height);
    
    g_object_unref(buffer);
    return strips;
}


bool isGrayscaleImage(GimpImage* image) {
    GimpImageBaseType base_type = gimp_image_get_base_type(image);
    
    return (base_type == GIMP_GRAY);
}

GimpValueArray* recognizing_barcode_bar_code_run(
    GimpProcedure* procedure,
    GimpImage* image,
    GimpDrawable** drawables,
    barCodeCfg& cfg) {

    GimpDrawable* original_drawable = drawables[0];
    gint x, y, width, height;
    // Получаем выбранную область
    if (!gimp_drawable_mask_intersect(original_drawable, &x, &y, &width, &height)) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CALLING_ERROR, NULL);
    }


    // 1. Конвертируем в grayscale
    if (!isGrayscaleImage(image)) {
        grayscaleCfg gray_cfg;
        GimpValueArray* gray_result = recognizing_barcode_grayscale_run(
            procedure, image, drawables, gray_cfg);

        
        if (g_value_get_enum(gimp_value_array_index(gray_result, 0)) != GIMP_PDB_SUCCESS)
            return gray_result;
        gimp_value_array_unref(gray_result);
    }
    

    // 2. Создаем новый слой - копию текущего
    GimpLayer* original_layer = GIMP_LAYER(original_drawable);

    GimpLayer* contrast_layer = gimp_layer_copy(original_layer);

    gimp_item_set_name(GIMP_ITEM(contrast_layer), "Contrast Analysis");
    
    // Добавляем слой в изображение
    gimp_image_insert_layer(image, contrast_layer, NULL, -1);
    
    // Обновляем отображение
    gimp_drawable_update(GIMP_DRAWABLE(contrast_layer), x, y, width, height);
    


    // 3. Применяем фильтр контраста к новому слою
    SchOpProcCfg scharr_cfg;
    // Настраиваем scharr_cfg по необходимости из cfg
    
    // Создаем массив drawables для нового слоя
    GimpDrawable* contrast_drawables[1] = { GIMP_DRAWABLE(contrast_layer) };
    
    GimpValueArray* contrast_result = recognizing_barcode_scharr_op_run(
        procedure, image, contrast_drawables, scharr_cfg);
    
    if (g_value_get_enum(gimp_value_array_index(contrast_result, 0)) != GIMP_PDB_SUCCESS)
        return contrast_result;
    gimp_value_array_unref(contrast_result);
    
    // 4. Получаем прямоугольник со штрих-кодом
    ContrastMatrixAnalyzerCfg matrix_cfg;
    matrix_cfg.pixel_threshold = cfg.pixel_threshold;
    matrix_cfg.min_contrast_pixels = cfg.min_contrast_pixels;
    matrix_cfg.region_size = cfg.region_size;
    matrix_cfg.log = cfg.log;
    matrix_cfg.draw = cfg.draw;
    GenRectangle rect;

    GimpValueArray* rect_result = recognizing_barcode_contrast_matrix_analyzer_run(
        procedure, image, contrast_drawables, matrix_cfg, rect);
    
    if (g_value_get_enum(gimp_value_array_index(rect_result, 0)) != GIMP_PDB_SUCCESS)
        return rect_result;
    gimp_value_array_unref(rect_result);
    
    // Теперь у нас есть:
    // 1. Оригинальное изображение в grayscale (original_drawable)
    // 2. Изображение с контрастом (contrast_drawable)
    // 3. 4 точки прямоугольника в rect

    GimpLayer* lines_layer = gimp_layer_new(image,
        "Layer of lines",
        width,
        height,
        GIMP_GRAYA_IMAGE,
        100.0,
        gimp_image_get_default_new_layer_mode(image));

    gimp_image_insert_layer(image, lines_layer, NULL, -1);
    
    std::vector<std::vector<float>> strips = getStrips(original_drawable, rect, cfg.NLines, GIMP_DRAWABLE(lines_layer), true);

    std::string ean13;
    if (!strips.empty()) {
        ean13 = Recognizer::decodingLines(strips);
    }

    printf("The most common code: %s\n", ean13.c_str());
    
    // Освобождаем ресурсы
    gimp_displays_flush();
    
    return gimp_procedure_new_return_values(procedure, GIMP_PDB_SUCCESS, NULL);
}

GimpValueArray* recognizing_barcode_bar_code(
    GimpProcedure* procedure,
    GimpRunMode run_mode,
    GimpImage* image,
    GimpDrawable** drawables,
    GimpProcedureConfig* config,
    gpointer run_data) {

    barCodeCfg cfg;
    try {
        cfg = recognizing_barcode_bar_code_ui(run_mode);
    }
    catch (...) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CANCEL, NULL);
    }

    return recognizing_barcode_bar_code_run(procedure, image, drawables, cfg);
}

