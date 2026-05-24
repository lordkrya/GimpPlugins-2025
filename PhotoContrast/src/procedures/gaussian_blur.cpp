#include "gaussian_blur.hpp"

using namespace photo_contrast;


gausBlurCfg photo_contrast_gaussian_blur_ui(GimpRunMode run_mode) {
    gausBlurCfg config = {5, 1.0f}; // Значения по умолчанию
    
    if (run_mode == GIMP_RUN_INTERACTIVE) {
        GtkWidget *dialog;
        GtkWidget *box;
        GtkWidget *label;
        GtkWidget *kernel_spin;
        GtkWidget *sigma_entry;
        GdkGeometry geometry;
        gint response;

        gimp_ui_init(PLUG_IN_UI_GAUS_BLUR);
        
        // Создаем диалог с кнопками Отмена и Запуск
        dialog = gimp_dialog_new("Photo Contrast Gaussian blur", PLUG_IN_UI_GAUS_BLUR,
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
        label = gtk_label_new("Gaussian Blur Parameters:");
        gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        // Поле для размера ядра
        GtkWidget *kernel_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), kernel_box, FALSE, FALSE, 1);
        gtk_widget_show(kernel_box);

        label = gtk_label_new("Kernel radius:");
        gtk_box_pack_start(GTK_BOX(kernel_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        kernel_spin = gtk_spin_button_new_with_range(1, 10, 1);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(kernel_spin), 2);
        gtk_box_pack_start(GTK_BOX(kernel_box), kernel_spin, FALSE, FALSE, 1);
        gtk_widget_show(kernel_spin);

        // Поле для sigma
        GtkWidget *sigma_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), sigma_box, FALSE, FALSE, 1);
        gtk_widget_show(sigma_box);

        label = gtk_label_new("Sigma:");
        gtk_box_pack_start(GTK_BOX(sigma_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        // Создаем поле ввода вместо spin button
        sigma_entry = gtk_entry_new();
        gtk_entry_set_text(GTK_ENTRY(sigma_entry), "1.0");
        gtk_entry_set_max_length(GTK_ENTRY(sigma_entry), 10); // Максимальная длина
        gtk_entry_set_width_chars(GTK_ENTRY(sigma_entry), 10); // Ширина в символах
        
        gtk_box_pack_start(GTK_BOX(sigma_box), sigma_entry, FALSE, FALSE, 1);
        gtk_widget_show(sigma_entry);

        // Добавляем подсказку
        gtk_widget_set_tooltip_text(sigma_entry, "Enter sigma value: (0.1 - 100.0)");


        // Запускаем диалог
        gtk_widget_show(dialog);
        
        response = gimp_dialog_run(GIMP_DIALOG(dialog));
        
        if (response == GTK_RESPONSE_OK) {
            const gchar *sigma_text = gtk_entry_get_text(GTK_ENTRY(sigma_entry));
            gdouble sigma_value = g_ascii_strtod(sigma_text, NULL);
            
            if (sigma_value <= 0.0 || sigma_value > 100.0) {
                GtkWidget *error_dialog = gtk_message_dialog_new(GTK_WINDOW(dialog),
                                                                GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR, GTK_BUTTONS_OK,
                                                                "Sigma value must be between 0.1 and 100.0");
                gtk_dialog_run(GTK_DIALOG(error_dialog));
                gtk_widget_destroy(error_dialog);
                gtk_widget_destroy(dialog);
                throw std::runtime_error("Error in the UI");
            } else {
                config.sigma = (float)sigma_value;
                config.kernel_radius = (size_t)gtk_spin_button_get_value(GTK_SPIN_BUTTON(kernel_spin));
            }
        } else {
            gtk_widget_destroy(dialog);
            throw std::runtime_error("Error in the UI");
        }

        gtk_widget_destroy(dialog);
    }
    
    return config;
}

GimpValueArray* photo_contrast_gaussian_blur_run(GimpProcedure *procedure,
												GimpImage *image,
												GimpDrawable **drawables,
												gausBlurCfg& cfg) {

    GimpDrawable *drawable = drawables[0];
    gint x, y, width, height;
    
    // Получаем выбранную область внутри выбранного слоя
    if (!gimp_drawable_mask_intersect(drawable, &x, &y, &width, &height)) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CALLING_ERROR, NULL);
    }
    
    // Получаем буфер пикселей
    GeglBuffer *buffer = gimp_drawable_get_buffer(drawable);
    GeglBuffer *shadow_buffer = gimp_drawable_get_shadow_buffer(drawable);
    
    // Получаем формат буфера
    const Babl *format = gegl_buffer_get_format(buffer);
    const gint nc = babl_format_get_n_components(format);
    gboolean has_alpha = babl_format_has_alpha(format);
	if (nc < 3) {
		format = (has_alpha) ? babl_format("Y'A float") : babl_format("Y' float");
	} else {
		format = (has_alpha) ? babl_format("R'G'B'A float") : babl_format("R'G'B' float");
	}
    
    // Выделяем память под пиксели
    gfloat* in_pixels = (gfloat*) gegl_malloc(sizeof(gfloat) * width * height * nc);
    gfloat* out_pixels = (gfloat*) gegl_malloc(sizeof(gfloat) * width * height * nc);
    
    // Читаем всю область
    gegl_buffer_get(buffer,
                   GEGL_RECTANGLE(x, y, width, height),
                   1.0, format, in_pixels,
                   GEGL_AUTO_ROWSTRIDE, GEGL_ABYSS_NONE);

    // Параметры Гауссова размытия
    gint kernel_radius = cfg.kernel_radius;
    const gint kernel_size = (kernel_radius * 2) + 1;
    const gfloat sigma = cfg.sigma;
    
    // Создаем Гауссово ядро
    gfloat kernel[kernel_size][kernel_size];
    gfloat sum = 0.0f;
    
    // Вычисляем значения ядра
    for (gint i = -kernel_radius; i <= kernel_radius; i++) {
        for (gint j = -kernel_radius; j <= kernel_radius; j++) {
            gfloat value = exp(-(i*i + j*j) / (2 * sigma * sigma));
            kernel[i+kernel_radius][j+kernel_radius] = value;
            sum += value;
        }
    }
    
    // Нормализуем ядро
    for (gint i = 0; i < kernel_size; i++) {
        for (gint j = 0; j < kernel_size; j++) {
            kernel[i][j] /= sum;
        }
    }

    gfloat result[nc];
    // Применяем Гауссово размытие
    for (gint y_pos = 0; y_pos < height; y_pos++) {
        for (gint x_pos = 0; x_pos < width; x_pos++) {
            memset(result, 0, sizeof(gfloat) * nc);
            // Применяем свертку с ядром
            for (gint ky = -kernel_radius; ky <= kernel_radius; ky++) {
                for (gint kx = -kernel_radius; kx <= kernel_radius; kx++) {
                    gint sample_x = CLAMP(x_pos + kx, 0, width - 1);
                    gint sample_y = CLAMP(y_pos + ky, 0, height - 1);
                    
                    gint index = (sample_y * width + sample_x) * nc;
                    gfloat weight = kernel[ky+kernel_radius][kx+kernel_radius];
                    
                    for (gint c = 0; c < nc; c++) {
                        result[c] += in_pixels[index + c] * weight;
                    }
                }
            }
            
            // Записываем результат
            gint out_index = (y_pos * width + x_pos) * nc;
            for (gint c = 0; c < nc; c++) {
                out_pixels[out_index + c] = result[c];
            }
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

GimpValueArray* photo_contrast_gaussian_blur	(GimpProcedure *procedure,
												GimpRunMode run_mode,
												GimpImage *image,
												GimpDrawable **drawables,
												GimpProcedureConfig *config,
												gpointer run_data) {

    gausBlurCfg cfg;
    try {
        cfg = photo_contrast_gaussian_blur_ui(run_mode);
    } catch(...) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CANCEL, NULL);
    }

    return photo_contrast_gaussian_blur_run(procedure, image, drawables, cfg);
}
