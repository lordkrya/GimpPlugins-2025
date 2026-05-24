#include "normalizing_the_histogram.hpp"

namespace photo_contrast {
float standartCurve(float x) { return x; }
float STypeCurve(float x) { return x*x*(3.0f - 2.0f*x); }
}

using namespace photo_contrast;

normHistCfg photo_contrast_normalizing_the_histogram_ui(GimpRunMode run_mode) {
    normHistCfg config;
    
    if (run_mode == GIMP_RUN_INTERACTIVE) {
        GtkWidget *dialog;
        GtkWidget *box;
        GtkWidget *label;
        GtkWidget *min_entry;
        GtkWidget *max_entry;
        GtkWidget *curve_combo;
        GdkGeometry geometry;
        gint response;

        gimp_ui_init(PLUG_IN_NORM_HIST);
        
        // Создаем диалог с кнопками Отмена и Запуск
        dialog = gimp_dialog_new("Normalize Histogram", PLUG_IN_NORM_HIST,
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
        label = gtk_label_new("Histogram normalization parameters:");
        gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        // Поле для minCut
        GtkWidget *min_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), min_box, FALSE, FALSE, 1);
        gtk_widget_show(min_box);

        label = gtk_label_new("Min Cut (%):");
        gtk_box_pack_start(GTK_BOX(min_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        min_entry = gtk_entry_new();
        gtk_entry_set_text(GTK_ENTRY(min_entry), "0.0");
        gtk_entry_set_max_length(GTK_ENTRY(min_entry), 10);
        gtk_entry_set_width_chars(GTK_ENTRY(min_entry), 10);
        gtk_widget_set_tooltip_text(min_entry, "Percentage of pixels to clip from bottom (0-50)");
        gtk_box_pack_start(GTK_BOX(min_box), min_entry, FALSE, FALSE, 1);
        gtk_widget_show(min_entry);

        // Поле для maxCut
        GtkWidget *max_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), max_box, FALSE, FALSE, 1);
        gtk_widget_show(max_box);

        label = gtk_label_new("Max Cut (%):");
        gtk_box_pack_start(GTK_BOX(max_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        max_entry = gtk_entry_new();
        gtk_entry_set_text(GTK_ENTRY(max_entry), "0.0");
        gtk_entry_set_max_length(GTK_ENTRY(max_entry), 10);
        gtk_entry_set_width_chars(GTK_ENTRY(max_entry), 10);
        gtk_widget_set_tooltip_text(max_entry, "Percentage of pixels to clip from top (0-50)");
        gtk_box_pack_start(GTK_BOX(max_box), max_entry, FALSE, FALSE, 1);
        gtk_widget_show(max_entry);

        // Выбор типа кривой
        GtkWidget *curve_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), curve_box, FALSE, FALSE, 1);
        gtk_widget_show(curve_box);

        label = gtk_label_new("Curve Type:");
        gtk_box_pack_start(GTK_BOX(curve_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        curve_combo = gtk_combo_box_text_new();
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(curve_combo), "Standard Linear");
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(curve_combo), "S-Type Enhanced");
        gtk_combo_box_set_active(GTK_COMBO_BOX(curve_combo), 0);
        gtk_box_pack_start(GTK_BOX(curve_box), curve_combo, FALSE, FALSE, 1);
        gtk_widget_show(curve_combo);

        // Запускаем диалог
        gtk_widget_show(dialog);
        
        response = gimp_dialog_run(GIMP_DIALOG(dialog));
        
        if (response == GTK_RESPONSE_OK) {
            // Получаем значения minCut и maxCut
            const gchar *min_text = gtk_entry_get_text(GTK_ENTRY(min_entry));
            const gchar *max_text = gtk_entry_get_text(GTK_ENTRY(max_entry));
            
            gdouble min_value = g_ascii_strtod(min_text, NULL);
            gdouble max_value = g_ascii_strtod(max_text, NULL);
            
            // Проверяем корректность значений
            if (min_value < 0.0 || min_value > 50.0 || max_value < 0.0 || max_value > 50.0) {
                // Показываем сообщение об ошибке
                GtkWidget *error_dialog = gtk_message_dialog_new(GTK_WINDOW(dialog),
                                                                GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR, GTK_BUTTONS_OK,
                                                                "Percentage values must be between 0 and 50");
                gtk_dialog_run(GTK_DIALOG(error_dialog));
                gtk_widget_destroy(error_dialog);
                gtk_widget_destroy(dialog);
                throw std::runtime_error("Error in the UI");
            } else {
                config.minCut = (float)min_value / 100.0f;
                config.maxCut = (float)max_value / 100.0f;
                
                // Определяем выбранную кривую
                gint curve_index = gtk_combo_box_get_active(GTK_COMBO_BOX(curve_combo));
                if (curve_index == 0)
                    config.curve = standartCurve;
                else
                    config.curve = STypeCurve;
            }
        } else {
            gtk_widget_destroy(dialog);
            throw std::runtime_error("Error in the UI");
        }

        gtk_widget_destroy(dialog);
    }
    
    return config;
}

// Процентное отсечение
std::pair<gfloat, gfloat> photo_contrast_cutting(gfloat* in_pixels, gint total_pixels, gint nc, gint channel, gfloat minCut, gfloat maxCut) {
    gint histogram[256] = {0};
    
    for (gint i = 0; i < total_pixels; i++) {
        gfloat val = in_pixels[i * nc + channel];
        gint ind = (gint)(val * 255.0f);
        histogram[ind]++;
    }
    
    // Находим min_val и max_val для minCut и maxCut
    gint low_count = (gint)(total_pixels * minCut);
    gint high_count = (gint)(total_pixels * (1- maxCut));
    
    gfloat min_val = 0.0f;
    gfloat max_val = 1.0f;

    gint count = 0;
    for (gint i = 0; i < 256; i++) {
        count += histogram[i];
        if (count >= low_count) {
            min_val = i / 255.0f;
            break;
        }
    }

    count = 0;
    for (gint i = 0; i < 256; i++) {
        count += histogram[i];
        if (count >= high_count) {
            max_val = i / 255.0f;
            break;
        }
    }
    return {min_val, max_val};
}

GimpValueArray* photo_contrast_normalizing_the_histogram_run(GimpProcedure *procedure,
                                                            GimpImage *image,
                                                            GimpDrawable **drawables,
                                                            normHistCfg& cfg) {

    GimpDrawable *drawable = drawables[0];
    gint x, y, width, height;
    
    // Получаем выбранную область внутри выбранного слояW
    if (!gimp_drawable_mask_intersect(drawable, &x, &y, &width, &height)) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CALLING_ERROR, NULL);
    }
    
    // Получаем буфер пикселей
    GeglBuffer *buffer = gimp_drawable_get_buffer(drawable);
    GeglBuffer *shadow_buffer = gimp_drawable_get_shadow_buffer(drawable);
    gint total_pixels = width * height;
    
    // Получаем формат буфера
    const Babl *format = gegl_buffer_get_format(buffer);
    const gint nc = babl_format_get_n_components(format);
    gboolean has_alpha = babl_format_has_alpha(format);
	if (nc < 3)
		format = (has_alpha) ? babl_format("Y'A float") : babl_format("Y' float");
	else
		format = (has_alpha) ? babl_format("R'G'B'A float") : babl_format("R'G'B' float");
    
    // Выделяем память под пиксели
    gfloat* in_pixels = (gfloat*) gegl_malloc(sizeof(gfloat) * total_pixels * nc);
    gfloat* out_pixels = (gfloat*) gegl_malloc(sizeof(gfloat) * total_pixels * nc);
    
    // Читаем всю область
    gegl_buffer_get(buffer,
                   GEGL_RECTANGLE(x, y, width, height),
                   1.0, format, in_pixels,
                   GEGL_AUTO_ROWSTRIDE, GEGL_ABYSS_NONE);

    // Для каждого канала (кроме альфа) вычисляем гистограмму и нормализуем
    for (gint channel = 0; channel < (has_alpha ? nc - 1 : nc); channel++) {
        // Вычисляем минимальное и максимальное значение в канале
        std::pair<gfloat, gfloat> resVal = photo_contrast_cutting(in_pixels, total_pixels, nc, channel, cfg.minCut, cfg.maxCut);
        gfloat min_val = resVal.first;
        gfloat max_val = resVal.second;
        
        // Если все значения одинаковые, пропускаем нормализацию
        if (min_val >= max_val) {
            continue;
        }
        
        // Нормализуем канал - растягиваем гистограмму на весь диапазон [0, 1]
        gfloat range = max_val - min_val;
        
        for (gint i = 0; i < total_pixels; i++) {
            gint pixel_index = i * nc;
            gfloat normalized = (in_pixels[pixel_index + channel] - min_val) / range;

            normalized = cfg.curve(normalized);
            out_pixels[pixel_index + channel] = CLAMP(normalized, 0.0f, 1.0f);
        }
    }
    
    // Копируем альфа-канал если есть
    if (has_alpha) {
        gint alpha_channel = nc - 1;
        for (gint i = 0; i < total_pixels; i++) {
            out_pixels[i * nc + alpha_channel] = in_pixels[i * nc + alpha_channel];
        }
    }

	gegl_buffer_set(shadow_buffer,
				GEGL_RECTANGLE(x, y, width, height),
				0, format, out_pixels,
				GEGL_AUTO_ROWSTRIDE);

	gegl_free(in_pixels);
	gegl_free(out_pixels);

	g_object_unref(buffer);
	g_object_unref(shadow_buffer);
	
	gimp_drawable_merge_shadow(drawable, TRUE);
	gimp_drawable_update(drawable, x, y, width, height);
	gimp_displays_flush();

    return gimp_procedure_new_return_values(procedure, GIMP_PDB_SUCCESS, NULL);
}


GimpValueArray* photo_contrast_normalizing_the_histogram(GimpProcedure *procedure,
                                                        GimpRunMode run_mode,
                                                        GimpImage *image,
                                                        GimpDrawable **drawables,
                                                        GimpProcedureConfig *config,
                                                        gpointer run_data) {

    normHistCfg cfg;
    try {
        cfg = photo_contrast_normalizing_the_histogram_ui(run_mode);
    } catch(...) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CANCEL, NULL);
    }

    return photo_contrast_normalizing_the_histogram_run(procedure, image, drawables, cfg);
}

