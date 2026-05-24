#include "post_processing.hpp"

namespace photo_contrast {

float dilation(float y, float x) {
	if (x > y) return x;
	return y;
}

float erosion(float y, float x) {
	if (y > x) return x;
	return y;
}

}


using namespace photo_contrast;

postProcCfg photo_contrast_post_processing_ui			(GimpRunMode run_mode) {
    postProcCfg config;
    
    if (run_mode == GIMP_RUN_INTERACTIVE) {
        GtkWidget *dialog;
        GtkWidget *box;
        GtkWidget *label;
        GtkWidget *radius_spin;
        GtkWidget *option_combo;
        GdkGeometry geometry;
        gint response;

        gimp_ui_init(PLUG_IN_UI_POST_PROC);
        
        // Создаем диалог
        dialog = gimp_dialog_new("Post Processing", PLUG_IN_UI_POST_PROC,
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
        label = gtk_label_new("Post Processing Parameters:");
        gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        // Поле для радиуса ядра
        GtkWidget *radius_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), radius_box, FALSE, FALSE, 1);
        gtk_widget_show(radius_box);

        label = gtk_label_new("Kernel Radius:");
        gtk_box_pack_start(GTK_BOX(radius_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        radius_spin = gtk_spin_button_new_with_range(1, 10, 1);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(radius_spin), 1);
        gtk_box_pack_start(GTK_BOX(radius_box), radius_spin, FALSE, FALSE, 1);
        gtk_widget_show(radius_spin);

        // Выбор функции обработки
        GtkWidget *option_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(box), option_box, FALSE, FALSE, 1);
        gtk_widget_show(option_box);

        label = gtk_label_new("Operation:");
        gtk_box_pack_start(GTK_BOX(option_box), label, FALSE, FALSE, 1);
        gtk_widget_show(label);

        option_combo = gtk_combo_box_text_new();
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(option_combo), "Dilation");
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(option_combo), "Erosion");
        gtk_combo_box_set_active(GTK_COMBO_BOX(option_combo), 0);
        gtk_box_pack_start(GTK_BOX(option_box), option_combo, FALSE, FALSE, 1);
        gtk_widget_show(option_combo);

        // Запускаем диалог
        gtk_widget_show(dialog);
        
        response = gimp_dialog_run(GIMP_DIALOG(dialog));
        
        if (response == GTK_RESPONSE_OK) {
            // Получаем значения
            config.setKernelRadius(gtk_spin_button_get_value(GTK_SPIN_BUTTON(radius_spin)));
            
            gint option_index = gtk_combo_box_get_active(GTK_COMBO_BOX(option_combo));
            if (option_index == 0) {
                config.setOption(dilation, 0);
            } else {
                config.setOption(erosion, 1);
            }
        } else {
            gtk_widget_destroy(dialog);
            throw std::runtime_error("Error in the UI");
        }

        gtk_widget_destroy(dialog);
    }
    
    return config;
}


GimpValueArray* photo_contrast_post_processing_run  (GimpProcedure *procedure,
													GimpImage *image,
													GimpDrawable **drawables,
													postProcCfg &cfg) {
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


    const gint kernel_radius = cfg.getKernelRadius();
	const gfloat filling = cfg.getFillingOpt();
	printf(" THERE: %f  \n", filling);
	std::function<float(float, float)> funcOpt = cfg.getOption();
    gfloat res_vals[nc];

    for (gint y_pos = 0; y_pos < height; y_pos++) {
        for (gint x_pos = 0; x_pos < width; x_pos++) {
            gint out_index = (y_pos * width + x_pos) * nc;
			std::fill(res_vals, res_vals + nc, filling);

			for (gint ky = -kernel_radius; ky <= kernel_radius; ky++) {
				for (gint kx = -kernel_radius; kx <= kernel_radius; kx++) {
					gint sample_x = CLAMP(x_pos + kx, 0, width - 1);
					gint sample_y = CLAMP(y_pos + ky, 0, height - 1);
					
					gint in_index = (sample_y * width + sample_x) * nc;
					for (gint c = 0; c < nc; c++) {
						gfloat sample_val = in_pixels[in_index + c];
						res_vals[c] = funcOpt(res_vals[c], sample_val);
					}
				}
			}
			
			for (gint c = 0; c < nc; c++) {
				out_pixels[out_index + c] = res_vals[c];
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


GimpValueArray* photo_contrast_post_processing	(GimpProcedure *procedure,
												GimpRunMode run_mode,
												GimpImage *image,
												GimpDrawable **drawables,
												GimpProcedureConfig *config,
												gpointer run_data) {
    postProcCfg cfg;
    try {
        cfg = photo_contrast_post_processing_ui(run_mode);
    } catch(...) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CANCEL, NULL);
    }

    return photo_contrast_post_processing_run(procedure, image, drawables, cfg);
}
