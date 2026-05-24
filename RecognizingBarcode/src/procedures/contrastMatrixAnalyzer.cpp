#include "ContrastMatrixAnalyzer.hpp"

using namespace recognizing_barcode;

ContrastMatrixAnalyzerCfg recognizing_barcode_contrast_matrix_analyzer_ui(GimpRunMode run_mode) {
    ContrastMatrixAnalyzerCfg config = {};
    
    if (run_mode == GIMP_RUN_INTERACTIVE) {
        GtkWidget* dialog;
        GtkWidget* box;
        GtkWidget* label;
        GtkWidget* threshold_spin;
        GtkWidget* min_pixels_spin;
        GtkWidget* region_size_spin;
        GtkWidget* diagonal_check;
        GtkWidget* drawable_check;
        GdkGeometry geometry;
        gint response;

        gimp_ui_init(PLUG_IN_UI_CONTRAST_MATRIX_ANALYZER);
        
        // Создаем диалог
        dialog = gimp_dialog_new("Photo Contrast - Matrix Analyzer",
            PLUG_IN_UI_CONTRAST_MATRIX_ANALYZER,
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
        label = gtk_label_new("Contrast Region Analysis Parameters:");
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



std::pair<float, float> getThirdPoint(float x1, float y1, float x2, float y2, const GenVector& vectorRes) {
    std::pair<float, float> res;

    GenVector diag = {x2 - x1, - y2 + y1};
    float d = diag.length();
    diag.normalize();

    float l = d * (diag * vectorRes);

    if (vectorRes.x_ >= 0) {
        res.first = x1 + l * vectorRes.x_;
        res.second = y1 - l * vectorRes.y_;
    } else {
        res.first = x2 - l * vectorRes.x_;
        res.second = y2 + l * vectorRes.y_;
    }
    return res;
}


void drawRectangle(GimpImage* image, gint width, gint height, const gdouble *points, size_t N) {
    // Создаем новый слой
    GimpLayer* rectangle_layer = gimp_layer_new(image,
        "Barcode Rectangle", 
        width, 
        height,
        GIMP_GRAYA_IMAGE,
        100.0,
        gimp_image_get_default_new_layer_mode(image));
        
    gimp_image_insert_layer(image, rectangle_layer, NULL, 0);
    
    // Создаем выделение в виде полигона по 4 точкам
    gimp_image_select_polygon(image, 
        GIMP_CHANNEL_OP_REPLACE,
        N,  // количество значений (4 точки × 2 координаты)
        points);
    
    // Заливаем или обводим выделение
    GeglColor* color = gegl_color_new("white");
    gimp_context_set_foreground(color);
    
    gimp_drawable_edit_stroke_selection(GIMP_DRAWABLE(rectangle_layer));
    
    g_object_unref(color);
    gimp_selection_none(image);
}


GenRectangle calcRectangle(GimpImage* image,
                    std::pair<size_t, size_t> shiftsXY,
                    const std::pair<std::vector<int>, std::vector<int>>& borders, 
                    const ContrastMatrixAnalyzerCfg& cfg, 
                    const GenVector& vectorRes,
                    gint width,
                    gint height,
                    bool drawable = true) {
    
    if (borders.first.empty() || borders.second.empty()) {
        return {};
    }
    
    // Вычисляем координаты двух противоположных углов прямоугольника
    float x1, y1, x2, y2, x3, y3;
    if (vectorRes.x_ >= 0) {
        x1 = static_cast<float>((shiftsXY.first + borders.first[borders.first.size() - 1]) * cfg.region_size);
        y1 = static_cast<float>((shiftsXY.second + borders.first.size() - 1) * cfg.region_size);
        
        x2 = static_cast<float>((shiftsXY.first + borders.second[0]) * cfg.region_size);
        y2 = static_cast<float>((shiftsXY.second + 0) * cfg.region_size);
    } else {
        x1 = static_cast<float>((shiftsXY.first + borders.first[0]) * cfg.region_size);
        y1 = static_cast<float>((shiftsXY.second + 0) * cfg.region_size);
        
        x2 = static_cast<float>((shiftsXY.first + borders.second[borders.second.size() - 1]) * cfg.region_size);
        y2 = static_cast<float>((shiftsXY.second + borders.second.size() - 1) * cfg.region_size);
    }

    x1 -= 1.0 * static_cast<float>(cfg.region_size);
    x2 += 1.5 * static_cast<float>(cfg.region_size);
    
    auto thirdPair = getThirdPoint(x1, y1, x2, y2, vectorRes);
    x3 = thirdPair.first;
    y3 = thirdPair.second;

    // Вычисляем 4-ю точку по свойству параллелограмма: p4 = p1 + (p3 - p2)
    float x4 = x1 + (x2 - x3);
    float y4 = y1 + (y2 - y3);
    
    if (drawable) {
        // Создаем массив точек для полигона
        size_t size = 8;
        const gdouble points[size] = {
            static_cast<gdouble>(x1), static_cast<gdouble>(y1),
            static_cast<gdouble>(x3), static_cast<gdouble>(y3),
            static_cast<gdouble>(x2), static_cast<gdouble>(y2),
            static_cast<gdouble>(x4), static_cast<gdouble>(y4)
        };
        drawRectangle(image, width, height, points, size);
    }

    if (vectorRes.x_ >= 0) {
        return GenRectangle({x1, y1}, {x3, y3}, {x2, y2}, {x4, y4});
    } else {
        return GenRectangle({x4, y4}, {x1, y1}, {x3, y3}, {x2, y2});
    }
}


GimpValueArray* recognizing_barcode_contrast_matrix_analyzer_run(
    GimpProcedure* procedure,
    GimpImage* image,
    GimpDrawable** drawables,
    ContrastMatrixAnalyzerCfg& cfg,
    GenRectangle& rect) {

    GimpDrawable* drawable = drawables[0];
    gint x, y, width, height;
    
    // Получаем выбранную область
    if (!gimp_drawable_mask_intersect(drawable, &x, &y, &width, &height)) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CALLING_ERROR, NULL);
    }
    
    // Получаем буфер пикселей
    GeglBuffer* buffer = gimp_drawable_get_buffer(drawable);
    
    // Получаем формат буфера
    const Babl *format = babl_format("Y' float");
    const gint nc = babl_format_get_n_components(format);

    // Выделяем память под пиксели
    gint total_pixels = width * height;
    gfloat* pixels = (gfloat*)gegl_malloc(sizeof(gfloat) * total_pixels * nc);
    
    // Читаем всю область
    gegl_buffer_get(buffer,
        GEGL_RECTANGLE(x, y, width, height),
        1.0, format, pixels,
        GEGL_AUTO_ROWSTRIDE, GEGL_ABYSS_NONE);
    

    // ========== РАБОТА С МАТРИЦЕЙ ==========

    // Выбор самых контрастных областей
    auto matrix = cfg.analyzeRegions(reinterpret_cast<float*>(pixels), width, height, nc, nc);

    // Эрозия по группам
    matrix = cfg.analyzeGroups(matrix);
    if (cfg.log) cfg.printMatrixToConsole(matrix);

    // Поиск BFS для поиска компонент связности
    ConnectedComponents components = {};
    components.findComponents(matrix);
    // Вывод отладочной информации о компонентах связности
    if (cfg.log) components.printConnectedComponents();

    // Обрезаем матрицу до нужных размеоров
    matrix = components.extractComponentMatrix(components.getLargestIndex());
    std::pair<size_t, size_t> shiftsXY = components.getComponentShift(components.getLargestIndex());
    if (cfg.log) cfg.printMatrixToConsole(matrix);

    shiftsXY.second += GenRectangle::cuttingOY(matrix, 0.2, 0.1, true);
    shiftsXY.second += GenRectangle::cuttingOY(matrix, 0.2, 0.3, false);
    if (cfg.log) cfg.printMatrixToConsole(matrix);

    std::pair<std::vector<int>, std::vector<int>> borders =
        GenRectangle::extractBorders(matrix);

    GenVector vectorLeft(borders.first), vectorRight(borders.second);
    GenVector vectorRes = vectorLeft + vectorRight;
    vectorRes.normalize();

    if (cfg.log) vectorLeft.printDebug("vectorLeft");
    if (cfg.log) vectorRight.printDebug("vectorRight");
    if (cfg.log) vectorRes.printDebug("vectorRes");

    // ========== КОНЕЦ РАБОТЫ С МАТРИЦЕЙ ==========
    
    // Отрисовка прямоугольника в новом слое

    rect = calcRectangle(image, shiftsXY, borders, cfg, vectorRes, width, height, cfg.draw);

    // Освобождаем ресурсы
    gegl_free(pixels);
    g_object_unref(buffer);
    
    // Обновляем отображение (изображение не изменяется, но обновляем для завершения операции)
    gimp_displays_flush();
    
    return gimp_procedure_new_return_values(procedure, GIMP_PDB_SUCCESS, NULL);
}

GimpValueArray* recognizing_barcode_contrast_matrix_analyzer(
    GimpProcedure* procedure,
    GimpRunMode run_mode,
    GimpImage* image,
    GimpDrawable** drawables,
    GimpProcedureConfig* config,
    gpointer run_data) {
    
    ContrastMatrixAnalyzerCfg cfg;
    try {
        cfg = recognizing_barcode_contrast_matrix_analyzer_ui(run_mode);
    }
    catch (...) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CANCEL, NULL);
    }

    GenRectangle rect;
    return recognizing_barcode_contrast_matrix_analyzer_run(procedure, image, drawables, cfg, rect);
}
