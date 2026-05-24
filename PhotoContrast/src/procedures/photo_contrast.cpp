#include "photo_contrast.hpp"

#define KERNEL_5x5_CSTM -1, -1,   -1, -1, -1, \
                        -1, 32,   32, 32, -1, \
                        -1, 32, -240, 32, -1, \
                        -1, 32,   32, 32, -1, \
                        -1, -1,   -1, -1, -1

#define KERNEL_5x5_FULL -1,  0,   -1,  0, -1, \
                         0, 16,   16, 16,  0, \
                        -1, 16, -120, 16, -1, \
                         0, 16,   16, 16,  0, \
                        -1,  0,   -1,  0, -1

#define KERNEL_5x5_PART  0,  0,  -1,  0,  0, \
                         0,  0,  16,  0,  0, \
                        -1, 16, -60, 16, -1, \
                         0,  0,  16,  0,  0, \
                         0,  0,  -1,  0,  0

#define KERNEL_3x3_FULL 1,  1,  1, \
                        1, -8,  1, \
                        1,  1,  1
                        
#define KERNEL_3x3_PART 0,  1,  0, \
                        1, -4,  1, \
                        0,  1,  0

using namespace photo_contrast;

photoContProcCfg photo_contrast_photo_contrast_ui(GimpRunMode run_mode) {
    photoContProcCfg config;
    
    if (run_mode == GIMP_RUN_INTERACTIVE) {
        GtkWidget *dialog;
        GtkWidget *box;
        GtkWidget *label;
        GtkWidget *order_radio1, *order_radio2, *order_radio3;
        GtkWidget *diagonal_check;
        GtkWidget *norm_spin;
        GdkGeometry geometry;
        gint response;

        gimp_ui_init(PLUG_IN_UI_PHOTO_CON);
        
        // Создаем диалог
        dialog = gimp_dialog_new("Photo Contrast - Laplace Edge Detection", 
                                PLUG_IN_UI_PHOTO_CON,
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
        label = gtk_label_new("Laplace Edge Detection Parameters:");
        gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        // Выбор порядка приближения
        GtkWidget *order_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
        gtk_box_pack_start(GTK_BOX(box), order_box, FALSE, FALSE, 1);
        gtk_widget_show(order_box);

        label = gtk_label_new("Approximation Order:");
        gtk_box_pack_start(GTK_BOX(order_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        // Радио-кнопки для выбора порядка
        order_radio1 = gtk_radio_button_new_with_label(NULL, "2nd Order (3x3 kernel)");
        gtk_box_pack_start(GTK_BOX(order_box), order_radio1, FALSE, FALSE, 1);
        gtk_widget_show(order_radio1);

        order_radio2 = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(order_radio1),
                                                                  "4th Order (5x5 kernel)");
        gtk_box_pack_start(GTK_BOX(order_box), order_radio2, FALSE, FALSE, 1);
        gtk_widget_show(order_radio2);

        order_radio3 = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(order_radio1),
                                                                  "4th Order (5x5 kernel + add.curves)");
        gtk_box_pack_start(GTK_BOX(order_box), order_radio3, FALSE, FALSE, 1);
        gtk_widget_show(order_radio3);

        // По умолчанию выбираем 2nd order
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(order_radio1), TRUE);

        // Флажок для диагоналей
        GtkWidget *diagonal_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), diagonal_box, FALSE, FALSE, 1);
        gtk_widget_show(diagonal_box);

        diagonal_check = gtk_check_button_new_with_label("Include Diagonals");
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(diagonal_check), TRUE);
        gtk_box_pack_start(GTK_BOX(diagonal_box), diagonal_check, FALSE, FALSE, 1);
        gtk_widget_show(diagonal_check);

        // Поле для нормирующего множителя
        GtkWidget *norm_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), norm_box, FALSE, FALSE, 1);
        gtk_widget_show(norm_box);

        label = gtk_label_new("Normalization Factor:");
        gtk_box_pack_start(GTK_BOX(norm_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        norm_spin = gtk_spin_button_new_with_range(0.01, 10.0, 0.01);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(norm_spin), 1.0);
        gtk_box_pack_start(GTK_BOX(norm_box), norm_spin, FALSE, FALSE, 1);
        gtk_widget_show(norm_spin);

        // Запускаем диалог
        gtk_widget_show(dialog);
        
        response = gimp_dialog_run(GIMP_DIALOG(dialog));
        
        if (response == GTK_RESPONSE_OK) {
            // Получаем значения из UI
            gboolean use_4th_order = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(order_radio2));
            gboolean use_cstm_order = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(order_radio3));
            gboolean include_diagonals = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(diagonal_check));
            config.norm = gtk_spin_button_get_value(GTK_SPIN_BUTTON(norm_spin));
            
            // Создаем соответствующее ядро
            std::vector<float> kernel;
            
            if (use_4th_order) {
                // 4th order 5x5 kernel
                if (include_diagonals) {
                    // 5x5 с диагоналями
                    kernel = { KERNEL_5x5_FULL };
                } else {
                    // 5x5 только ортогональные
                    kernel = { KERNEL_5x5_PART };
                }
            } else if(use_cstm_order) {
                kernel = { KERNEL_5x5_CSTM };
            } else {
                // 2nd order 3x3 kernel
                if (include_diagonals) {
                    // 3x3 с диагоналями
                    kernel = { KERNEL_3x3_FULL };
                } else {
                    // 3x3 только ортогональные
                    kernel = { KERNEL_3x3_PART };
                }
            }
            

            config.oper = disLaplaceOp<float>(std::move(kernel));
        } else {
            gtk_widget_destroy(dialog);
            throw std::runtime_error("Error in the UI");
        }

        gtk_widget_destroy(dialog);
    } else {
        std::vector<float> default_kernel = { KERNEL_3x3_FULL };
        config.oper = disLaplaceOp<float>(std::move(default_kernel));
        config.norm = 1.0f;
    }
    
    return config;
}


GimpValueArray* photo_contrast_photo_contrast_run   (GimpProcedure *procedure,
													GimpImage *image,
													GimpDrawable **drawables,
													photoContProcCfg &cfg) {
    GimpDrawable *drawable = drawables[0];
    gint x, y, width, height;
    
    // Получаем выбранную область
    if (!gimp_drawable_mask_intersect(drawable, &x, &y, &width, &height)) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CALLING_ERROR, NULL);
    }
    
    // Получаем буфер пикселей
    GeglBuffer *buffer = gimp_drawable_get_buffer(drawable);
    GeglBuffer *shadow_buffer = gimp_drawable_get_shadow_buffer(drawable);
    gint total_pixels = width * height;
    
    // Получаем формат буфера и преобразуем в grayscale
    const Babl *format = gegl_buffer_get_format(buffer);
    const gint nc = babl_format_get_n_components(format);
    gboolean has_alpha = babl_format_has_alpha(format);
	if (nc < 3)
		format = (has_alpha) ? babl_format("Y'A float") : babl_format("Y' float");
	else
		format = (has_alpha) ? babl_format("R'G'B'A float") : babl_format("R'G'B' float");
    
    // Выделяем память под пиксели
    gfloat* in_pixels = (gfloat*) gegl_malloc(sizeof(gfloat) * total_pixels * nc);
    gfloat* out_pixels = (gfloat*) gegl_calloc(total_pixels * nc, sizeof(gfloat));
    
    // Читаем всю область
    gegl_buffer_get(buffer,
                   GEGL_RECTANGLE(x, y, width, height),
                   1.0, format, in_pixels,
                   GEGL_AUTO_ROWSTRIDE, GEGL_ABYSS_NONE);

    // last_c - последний обрабатываемый канал
    // oper - оператор Лапласа
    int last_c = has_alpha ? nc - 1 : nc;
    const disLaplaceOp<float>& oper = cfg.oper;
    float normK = cfg.norm;

    // Применяем оператор Лапласа
    for (gint y_pos = 0; y_pos < height; y_pos++) {
        for (gint x_pos = 0; x_pos < width; x_pos++) {

            gint out_index = (y_pos * width + x_pos) * nc;
            std::vector<float> result = 
                oper.calculate(reinterpret_cast<float*>(in_pixels), y_pos, x_pos, width, height, last_c, nc);

            for (gint c = 0; c < last_c; c++) {
                out_pixels[out_index + c] = CLAMP(fabsf(result[c]) * normK, 0.0f, 1.0f);
            }
            
            // Сохраняем альфа-канал если есть
            if (has_alpha) {
                out_pixels[out_index + last_c] = in_pixels[out_index + last_c];
            }
        }
    }

    gegl_buffer_set(shadow_buffer,
                GEGL_RECTANGLE(x, y, width, height),
                0, format, out_pixels,
                GEGL_AUTO_ROWSTRIDE);

    // Освобождаем ресурсы
    gegl_free(in_pixels);
    gegl_free(out_pixels);
    g_object_unref(buffer);
    g_object_unref(shadow_buffer);
    
    // Обновляем отображение
    gimp_drawable_merge_shadow(drawable, TRUE);
    gimp_drawable_update(drawable, x, y, width, height);
	gimp_displays_flush();

    return gimp_procedure_new_return_values(procedure, GIMP_PDB_SUCCESS, NULL);
}


GimpValueArray* photo_contrast_photo_contrast	(GimpProcedure *procedure,
												GimpRunMode run_mode,
												GimpImage *image,
												GimpDrawable **drawables,
												GimpProcedureConfig *config,
												gpointer run_data) {
    photoContProcCfg cfg;
    try {
        cfg = photo_contrast_photo_contrast_ui(run_mode);
    } catch(...) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CANCEL, NULL);
    }

    return photo_contrast_photo_contrast_run(procedure, image, drawables, cfg);
}
