#include "ScharrOperator.hpp"

using namespace recognizing_barcode;

SchOpProcCfg recognizing_barcode_scharr_op_ui(GimpRunMode run_mode) {
    SchOpProcCfg config;
    
    if (run_mode == GIMP_RUN_INTERACTIVE) {
        GtkWidget *dialog;
        GtkWidget *box;
        GtkWidget *label;
        GtkWidget *norm_spin;
        GdkGeometry geometry;
        gint response;

        gimp_ui_init(PLUG_IN_UI_SCHARR);

        // Создаем диалог
        dialog = gimp_dialog_new("Photo Contrast - Laplace Edge Detection", 
                                PLUG_IN_UI_SCHARR,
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

        // Поле для нормирующего множителя
        GtkWidget *norm_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), norm_box, FALSE, FALSE, 1);
        gtk_widget_show(norm_box);

        label = gtk_label_new("Normalization Factor:");
        gtk_box_pack_start(GTK_BOX(norm_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        norm_spin = gtk_spin_button_new_with_range(0.01, 1.0, 0.01);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(norm_spin), 0.05);
        gtk_box_pack_start(GTK_BOX(norm_box), norm_spin, FALSE, FALSE, 1);
        gtk_widget_show(norm_spin);

        // Запускаем диалог
        gtk_widget_show(dialog);
        
        response = gimp_dialog_run(GIMP_DIALOG(dialog));
        
        if (response == GTK_RESPONSE_OK) {
            // Получаем значения из UI
            config.norm = gtk_spin_button_get_value(GTK_SPIN_BUTTON(norm_spin));
            // Создаем соответствующее ядро
            std::vector<float> kernel = { KERNEL_SCHARR_OPERATOR };
            std::vector<float> kernelInv = { KERNEL_SCHARR_OPERATOR_INV };

            config.oper = disLaplaceOp<float>(std::move(kernel));
            config.operInv = disLaplaceOp<float>(std::move(kernelInv));
        } else {
            gtk_widget_destroy(dialog);
            throw std::runtime_error("Error in the UI");
        }

        gtk_widget_destroy(dialog);
    } else {
        std::vector<float> kernel = { KERNEL_SCHARR_OPERATOR };
        std::vector<float> kernelInv = { KERNEL_SCHARR_OPERATOR_INV };

        config.oper = disLaplaceOp<float>(std::move(kernel));
        config.operInv = disLaplaceOp<float>(std::move(kernelInv));

        config.norm = 0.05f;
    }
    
    return config;
}


GimpValueArray* recognizing_barcode_scharr_op_run   (GimpProcedure *procedure,
													GimpImage *image,
													GimpDrawable **drawables,
													SchOpProcCfg &cfg) {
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
    int last_c = has_alpha ? nc - 1 : nc;


    // Применяем оператор Скара
    for (gint y_pos = 0; y_pos < height; y_pos++) {
        for (gint x_pos = 0; x_pos < width; x_pos++) {

            gint out_index = (y_pos * width + x_pos) * nc;
            std::vector<float> result = 
                cfg.calculate(reinterpret_cast<float*>(in_pixels), y_pos, x_pos, width, height, last_c, nc);

            for (gint c = 0; c < last_c; c++) {
                out_pixels[out_index + c] = CLAMP(fabsf(result[c]), 0.0f, 1.0f);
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


GimpValueArray* recognizing_barcode_scharr_op	(GimpProcedure *procedure,
												GimpRunMode run_mode,
												GimpImage *image,
												GimpDrawable **drawables,
												GimpProcedureConfig *config,
												gpointer run_data) {
    SchOpProcCfg cfg;
    try {
        cfg = recognizing_barcode_scharr_op_ui(run_mode);
    } catch(...) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CANCEL, NULL);
    }

    return recognizing_barcode_scharr_op_run(procedure, image, drawables, cfg);
}
