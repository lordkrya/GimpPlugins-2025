#include "object_search.hpp"

namespace photo_contrast {

bool allChannel(float* ptr, size_t count, float threshold) {
    bool result = true;
    for (size_t ind = 0; ind < count; ind++) {
        result = result && (ptr[ind] >= threshold);
    }
    return result;
}

bool maxChannel(float* ptr, size_t count, float threshold) {
    bool result = false;
    for (size_t ind = 0; ind < count; ind++) {
        result = result || (ptr[ind] >= threshold);
    }
    return result;
}

bool euclideanNorm(float* ptr, size_t count, float threshold) {
    float sum_squares = 0.0f;
    for (size_t ind = 0; ind < count; ind++) {
        sum_squares += ptr[ind] * ptr[ind];
    }
    return sqrtf(sum_squares) >= threshold;
}

bool luminance(float* ptr, size_t count, float threshold) {
    // Стандартные коэффициенты яркости: 0.299*R + 0.587*G + 0.114*B
    float result = 0;
    if (count >= 3) {
        result = 0.299f * ptr[0] + 0.587f * ptr[1] + 0.114f * ptr[2];
    } else if (count == 1) {
        result = ptr[0]; // Если уже grayscale
    } else {
        // Для других случаев - среднее значение
        for (size_t ind = 0; ind < count; ind++) {
            result += ptr[ind];
        }
        result = result / count;
    }
    return result >= threshold;
}

}

using namespace photo_contrast;


ObjectSearchCfg photo_contrast_object_search_ui(GimpRunMode run_mode) {
    ObjectSearchCfg config = {};
    
    if (run_mode == GIMP_RUN_INTERACTIVE) {
        GtkWidget *dialog;
        GtkWidget *box;
        GtkWidget *label;
        GtkWidget *threshold_spin;
        GtkWidget *min_size_entry;
        GtkWidget *max_size_entry;
        GtkWidget *function_combo;
        GdkGeometry geometry;
        gint response;

        gimp_ui_init(PLUG_IN_UI_OBJ_SEARCH);
        
        // Создаем диалог
        dialog = gimp_dialog_new("Object Search Parameters", 
                                PLUG_IN_UI_OBJ_SEARCH,
                                NULL, GTK_DIALOG_USE_HEADER_BAR,
                                gimp_standard_help_func, NULL,

                                "_Cancel", GTK_RESPONSE_CANCEL,
                                "_Run",    GTK_RESPONSE_OK,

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
        label = gtk_label_new("Object detection parameters:");
        gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        // Поле для порога
        GtkWidget *threshold_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), threshold_box, FALSE, FALSE, 1);
        gtk_widget_show(threshold_box);

        label = gtk_label_new("Threshold:");
        gtk_box_pack_start(GTK_BOX(threshold_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        threshold_spin = gtk_spin_button_new_with_range(0.01, 1.0, 0.01);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(threshold_spin), 0.5);
        gtk_box_pack_start(GTK_BOX(threshold_box), threshold_spin, FALSE, FALSE, 1);
        gtk_widget_show(threshold_spin);

        // Поле для минимального размера объекта
        GtkWidget *min_size_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), min_size_box, FALSE, FALSE, 1);
        gtk_widget_show(min_size_box);

        label = gtk_label_new("Min Object Size:");
        gtk_box_pack_start(GTK_BOX(min_size_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        min_size_entry = gtk_entry_new();
        gtk_entry_set_text(GTK_ENTRY(min_size_entry), "25");
        gtk_entry_set_max_length(GTK_ENTRY(min_size_entry), 10);
        gtk_entry_set_width_chars(GTK_ENTRY(min_size_entry), 10);
        gtk_widget_set_tooltip_text(min_size_entry, "Minimum pixels per object");
        gtk_box_pack_start(GTK_BOX(min_size_box), min_size_entry, FALSE, FALSE, 1);
        gtk_widget_show(min_size_entry);

        // Поле для максимального размера объекта
        GtkWidget *max_size_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), max_size_box, FALSE, FALSE, 1);
        gtk_widget_show(max_size_box);

        label = gtk_label_new("Max Object Size:");
        gtk_box_pack_start(GTK_BOX(max_size_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        max_size_entry = gtk_entry_new();
        gtk_entry_set_text(GTK_ENTRY(max_size_entry), "250");
        gtk_entry_set_max_length(GTK_ENTRY(max_size_entry), 10);
        gtk_entry_set_width_chars(GTK_ENTRY(max_size_entry), 10);
        gtk_widget_set_tooltip_text(max_size_entry, "Maximum pixels per object");
        gtk_box_pack_start(GTK_BOX(max_size_box), max_size_entry, FALSE, FALSE, 1);
        gtk_widget_show(max_size_entry);

        // Выбор функции
        GtkWidget *function_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), function_box, FALSE, FALSE, 1);
        gtk_widget_show(function_box);

        label = gtk_label_new("Detection Function:");
        gtk_box_pack_start(GTK_BOX(function_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        function_combo = gtk_combo_box_text_new();
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(function_combo), "Max(R,G,B)");
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(function_combo), "Euclidean Norm");
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(function_combo), "Luminance");
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(function_combo), "AllChannel");
        gtk_combo_box_set_active(GTK_COMBO_BOX(function_combo), 0);
        gtk_box_pack_start(GTK_BOX(function_box), function_combo, FALSE, FALSE, 1);
        gtk_widget_show(function_combo);

        // Запускаем диалог
        gtk_widget_show(dialog);
        
        response = gimp_dialog_run(GIMP_DIALOG(dialog));
        
        if (response == GTK_RESPONSE_OK) {
            // Получаем значения из UI
            config.threshold = (gfloat)gtk_spin_button_get_value(GTK_SPIN_BUTTON(threshold_spin));
            
            const gchar *min_text = gtk_entry_get_text(GTK_ENTRY(min_size_entry));
            const gchar *max_text = gtk_entry_get_text(GTK_ENTRY(max_size_entry));
            
            config.minSize = (size_t)strtoull(min_text, NULL, 10);
            config.maxSize = (size_t)strtoull(max_text, NULL, 10);

            if (config.minSize == 0 || config.maxSize == 0) {
                // Показываем сообщение об ошибке
                GtkWidget *error_dialog = gtk_message_dialog_new(GTK_WINDOW(dialog),
                                                                GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR, GTK_BUTTONS_OK,
                                                                "Max and Min sizes must be integer and more then 0");
                gtk_dialog_run(GTK_DIALOG(error_dialog));
                gtk_widget_destroy(error_dialog);
                gtk_widget_destroy(dialog);
                throw std::runtime_error("Error in the UI");
            }
            
            gint function_index = gtk_combo_box_get_active(GTK_COMBO_BOX(function_combo));
            switch(function_index) {
                case 0:
                    config.funcThreshold = maxChannel;
                    break;

                case 1:
                    config.funcThreshold = euclideanNorm;
                    break;

                case 2:
                    config.funcThreshold = luminance;
                    break;

                case 3:
                    config.funcThreshold = luminance;
                    break;
            }
        } else {
            gtk_widget_destroy(dialog);
            throw std::runtime_error("Error in the UI");
        }

        gtk_widget_destroy(dialog);
    }
    
    return config;
}


GimpValueArray* photo_contrast_object_search_run   (GimpProcedure *procedure,
                                                    GimpImage *image,
                                                    GimpDrawable **drawables,
                                                    ObjectSearchCfg &cfg) {

    GimpDrawable *drawable = drawables[0];
    gint x, y, width, height;
    
    if (!gimp_drawable_mask_intersect(drawable, &x, &y, &width, &height)) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CALLING_ERROR, NULL);
    }
    
    GeglBuffer *buffer = gimp_drawable_get_buffer(drawable);
    GeglBuffer *shadow_buffer;
    gint total_pixels = width * height;
    
    const Babl *format = gegl_buffer_get_format(buffer);
    const gint nc = babl_format_get_n_components(format);
    gboolean has_alpha = babl_format_has_alpha(format);
	if (nc < 3)
		format = (has_alpha) ? babl_format("Y'A float") : babl_format("Y' float");
	else
		format = (has_alpha) ? babl_format("R'G'B'A float") : babl_format("R'G'B' float");
    const Babl *out_format = babl_format("Y float");

    
    gfloat* in_pixels = (gfloat*) gegl_malloc(sizeof(gfloat) * total_pixels * nc);
    gfloat* debug_pixels = (gfloat*) gegl_calloc(total_pixels, sizeof(gfloat));
    
    gegl_buffer_get(buffer, GEGL_RECTANGLE(x, y, width, height), 1.0, format, in_pixels,
                   GEGL_AUTO_ROWSTRIDE, GEGL_ABYSS_NONE);


    std::vector<std::shared_ptr<PhotoObject>> groups;
    std::vector<gint> pixel_labels(total_pixels, 0); // 0 = нет группы
    
    const gfloat threshold = cfg.threshold;
    std::function<bool(float*, size_t, float)> funcThreshold = cfg.funcThreshold;
    gint max_c = has_alpha ? nc - 1 : nc;
    
    std::vector<gint> neighbor_labels;  // Для обработки соседей 2x2
    neighbor_labels.reserve(4);
    for (gint y_pos = 1; y_pos < height - 1; y_pos++) {
        for (gint x_pos = 1; x_pos < width - 1; x_pos++) {
            gint index = y_pos * width + x_pos;
            
            // 1. Проверяем порог 
            if (!funcThreshold(in_pixels + index * nc, max_c, threshold)) {
                continue; // Пиксель ниже порога
            }
            
            // 2. Ищем соседей с ненулевыми метками
            neighbor_labels.resize(0);
            
            for (gint dy = -1; dy <= 0; dy++) {
                for (gint dx = -1; dx <= 0; dx++) {                    
                    gint neighbor_index = (y_pos + dy) * width + (x_pos + dx);
                    gint neighbor_label = pixel_labels[neighbor_index];
                    
                    if (neighbor_label != 0) {
                        neighbor_labels.push_back(neighbor_label);
                    }
                }
            }
            
            // 3. Обрабатываем найденных соседей
            if (!neighbor_labels.empty()) {
                // Находим минимальную метку
                gint min_label = *neighbor_labels.begin();
                auto min_object = groups[min_label - 1]; // -1 т.к. метки начинаются с 1
                
                // Объединяем все найденные группы с минимальной
                for (auto label_it = neighbor_labels.begin() + 1; label_it != neighbor_labels.end(); label_it++) {
                    gint other_index = *label_it - 1;
                    auto other_object = groups[other_index];
                    if (other_object != min_object) { // Проверяем, не объединены ли уже
                        // Перенаправляем указатель и суммируем пиксели

                        min_object->countPixels += other_object->countPixels;

                        for (size_t other_group_index: other_object->group) {
                            groups[other_group_index - 1] = min_object;
                        }
                        min_object->group.merge(std::move(other_object->group));
                    }
                }
                
                // Присваиваем текущему пикселю минимальную метку
                pixel_labels[index] = min_label;
                min_object->countPixels++;
                
            } else {
                // Создаем новую группу
                auto new_object = std::make_shared<PhotoObject>(1, std::pair<size_t, size_t>(x_pos, y_pos), groups.size() + 1);
                
                groups.push_back(new_object);
                pixel_labels[index] = groups.size();
            }
        }
    }
    
    // 5. Фильтруем объекты по размеру и создаем debug визуализацию
    const size_t min_pixels = cfg.minSize; // Минимальный размер объекта
    const size_t max_pixels = cfg.maxSize; // Максимальный размер объекта
    std::unordered_set<std::shared_ptr<PhotoObject>> valid_objects;
    
    for (auto iter: groups) {
        auto& obj = iter;
        if (obj && obj->countPixels >= min_pixels && obj->countPixels <= max_pixels) {
            valid_objects.insert(obj);
        }
    }
    
    // Создаем debug визуализацию - закрашиваем валидные объекты
    for (gint i = 0; i < total_pixels; i++) {
        gint label = pixel_labels[i];
        if (label != 0) {
            auto obj = groups[label - 1];
            // Проверяем, что объект валидный
            auto iter = valid_objects.find(obj);
            if (iter != valid_objects.end()) {
                debug_pixels[i] = 0.5f * static_cast<float>(1 + label % 1000 / 1000);
            }
        }
    }
    
    GimpLayer *debug_layer = gimp_layer_new(image, "Object detection mask", 
                                          gimp_drawable_get_width(drawable), gimp_drawable_get_height(drawable),
                                          has_alpha ? GIMP_RGBA_IMAGE : GIMP_RGB_IMAGE,
                                          90.0, GIMP_LAYER_MODE_NORMAL);
    gimp_image_insert_layer(image, debug_layer, NULL, 0);

    shadow_buffer = gimp_drawable_get_shadow_buffer(GIMP_DRAWABLE(debug_layer));
    gegl_buffer_set(shadow_buffer, GEGL_RECTANGLE(x, y, width, height),
                   0, out_format, debug_pixels, GEGL_AUTO_ROWSTRIDE);

    gegl_free(in_pixels);
    gegl_free(debug_pixels);
    g_object_unref(buffer);
    g_object_unref(shadow_buffer);
    
    gimp_drawable_merge_shadow(GIMP_DRAWABLE(debug_layer), TRUE);
    gimp_drawable_update(GIMP_DRAWABLE(debug_layer), 0, 0, width, height);
    gimp_displays_flush();
        
    return gimp_procedure_new_return_values(procedure, GIMP_PDB_SUCCESS, NULL);
}

GimpValueArray* photo_contrast_object_search	(GimpProcedure *procedure,
												GimpRunMode run_mode,
												GimpImage *image,
												GimpDrawable **drawables,
												GimpProcedureConfig *config,
												gpointer run_data) {

    ObjectSearchCfg selected_option;
    try {
        selected_option = photo_contrast_object_search_ui(run_mode);
    } catch(...) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CANCEL, NULL);
    }

    return photo_contrast_object_search_run(procedure, image, drawables, selected_option);
}
