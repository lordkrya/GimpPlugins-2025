#include "grayscale.hpp"

// GIMP_PDB_SUCCESS - успех
// GIMP_PDB_CALLING_ERROR - ошибка вызова (нет слоя/выделения)
// GIMP_PDB_EXECUTION_ERROR - ошибка выполнения
// GIMP_PDB_CANCEL - отменено пользователем

using namespace recognizing_barcode;


grayscaleCfg recognizing_barcode_grayscale_ui            (GimpRunMode        run_mode) {
    if (run_mode == GIMP_RUN_INTERACTIVE) {
        GtkWidget        *dialog;
        GtkWidget        *box;
        GtkWidget        *widget;
        GtkWidget        *option_box;
        GtkWidget        *radio1, *radio2, *radio3, *radio4;
        GdkGeometry       geometry;
        gint              response;

        gimp_ui_init(PLUG_IN_UI_GRAYSCALE);
        
        // Создаем диалог с кнопками Отмена и Запуск
        dialog = gimp_dialog_new("Photo Contrast Grayscale", PLUG_IN_UI_GRAYSCALE,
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
        // расстояние между дочерними элементами в пикселях 12 (и в ширину и в длину)
        box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
        gtk_container_set_border_width(GTK_CONTAINER(box), 12);
        // Связывание окна box с содержимым dialog
        gtk_container_add(GTK_CONTAINER(gtk_dialog_get_content_area(GTK_DIALOG(dialog))), box);
        gtk_widget_show(box);

        // Добавляем описание
        widget = gtk_label_new("Choose a way to present the result:");
        gtk_box_pack_start(GTK_BOX(box), widget, FALSE, FALSE, 1);
        gtk_widget_show(widget);

        // Создаем контейнер для переключателей
        // Расстояние между текстом 6 пикселей
        option_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
        gtk_box_pack_start(GTK_BOX(box), option_box, FALSE, FALSE, 1);
        gtk_widget_show(option_box);

        // Создаем переключатели
        radio1 = gtk_radio_button_new_with_label(NULL, "Creating a new image (Recommended)");
        gtk_box_pack_start(GTK_BOX(option_box), radio1, FALSE, FALSE, 1);
        gtk_widget_show(radio1);

        radio2 = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(radio1),
                                                            "Creating a new channel");
        gtk_box_pack_start(GTK_BOX(option_box), radio2, FALSE, FALSE, 1);
        gtk_widget_show(radio2);

        radio3 = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(radio1),
                                                            "Pseudo-grayscale saving channels");
        gtk_box_pack_start(GTK_BOX(option_box), radio3, FALSE, FALSE, 1);
        gtk_widget_show(radio3);

        radio4 = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(radio1),
                                                            "Auto-convert into grayscale");
        gtk_box_pack_start(GTK_BOX(option_box), radio4, FALSE, FALSE, 1);
        gtk_widget_show(radio4);

        // По умолчанию выбираем первый вариант
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(radio4), TRUE);

        // Запускаем диалог
        response = gimp_dialog_run(GIMP_DIALOG(dialog));
        if (response == GTK_RESPONSE_OK) {
            // Определяем выбранный вариант
            grayscaleOption selected_option;
            if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(radio1)))
                selected_option = grayscaleOption::NewImage;
            else if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(radio2)))
                selected_option = grayscaleOption::NewChannel;
            else if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(radio3)))
                selected_option = grayscaleOption::PseudoGrayscale;
            else if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(radio4)))
                selected_option = grayscaleOption::AutoConvert;
            
            gtk_widget_destroy(dialog);
            return selected_option;
        } else {
            gtk_widget_destroy(dialog);
            throw std::runtime_error("Error in the UI");
        }
    }
    // Для неинтерактивного режима используем значение по умолчанию
    return {};
}

GimpValueArray* recognizing_barcode_grayscale_run(GimpProcedure      *procedure,
				 						    GimpImage           *image,
				 						    GimpDrawable        **drawables,
                                            grayscaleCfg&       selected_option) {

    if (selected_option.option == grayscaleOption::AutoConvert) {
        gimp_image_convert_grayscale(image);
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_SUCCESS, NULL);
    }

    GimpDrawable *drawable = drawables[0];
    gint x, y, width, height;
    
    // Получаем выбранную область внутри выбранного слоя
    if (!gimp_drawable_mask_intersect(drawable, &x, &y, &width, &height)) {
		// GIMP_PDB_CALLING_ERROR - ошибка вызова (нет слоя/выделения)
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CALLING_ERROR, NULL);
    }
    
    // Получаем буфер пикселей
    GeglBuffer *buffer = gimp_drawable_get_buffer(drawable);
    GeglBuffer *shadow_buffer;
    //GeglBuffer *shadow_buffer = gimp_drawable_get_shadow_buffer(drawable);
    
    // Получаем формат буфера
    const Babl *format = gegl_buffer_get_format(buffer);
    const gint nc = babl_format_get_n_components(format);
    gboolean has_alpha = babl_format_has_alpha(format);
	format = has_alpha ? babl_format("R'G'B'A float") : babl_format("R'G'B' float");
	const gint out_nc = has_alpha ? 2 : 1;
	const Babl *out_format = (out_nc == 2) ? babl_format("Y'A float") : babl_format("Y' float");
    
    // Выделяем память под все пиксели
    gfloat* in_pixels = (gfloat*) gegl_malloc(sizeof(gfloat) * width * height * nc);
    gfloat* out_pixels = (gfloat*) gegl_malloc(sizeof(gfloat) * width * height * out_nc);
    
    // Читаем всю область
    gegl_buffer_get(buffer,
                   GEGL_RECTANGLE(x, y, width, height),
                   1.0, format, in_pixels,
                   GEGL_AUTO_ROWSTRIDE, GEGL_ABYSS_NONE);

    // Обрабатываем пиксели
    for (gint i = 0; i < width * height; i++) {
        gfloat* in = in_pixels + (i * nc);
        gfloat* out = out_pixels + (i * out_nc);
        
        // RGB -> Grayscale
        gfloat gray = (gfloat)(0.299f * in[0] + 0.587f * in[1] + 0.114f * in[2]);
        out[0] = gray;
        
        if (has_alpha) {
            out[1] = in[3]; // Alpha канал
        }
    }

    switch(selected_option.option) {
    // Создаем слой grayscale в новом изображении изображении
        case grayscaleOption::NewImage: {
            GimpImage *gray_image = gimp_image_new(width, height, GIMP_GRAY);
            GimpLayer *gray_layer = gimp_layer_new(gray_image, "Grayscale", 
                                                width, height, 
                                                (has_alpha) ? (GIMP_GRAYA_IMAGE) : (GIMP_GRAY_IMAGE),
                                                100.0, GIMP_LAYER_MODE_NORMAL);
            gimp_image_insert_layer(gray_image, gray_layer, NULL, 0);

            shadow_buffer = gimp_drawable_get_shadow_buffer(GIMP_DRAWABLE(gray_layer));
            
            gegl_buffer_set(shadow_buffer,
                        GEGL_RECTANGLE(0, 0, width, height),
                        0, out_format, out_pixels,
                        GEGL_AUTO_ROWSTRIDE);

            gegl_free(in_pixels);
            gegl_free(out_pixels);
            // Эх, а достаточно было просто иметь shared_ptr
            g_object_unref(buffer);
            g_object_unref(shadow_buffer);
            
            gimp_drawable_merge_shadow(GIMP_DRAWABLE(gray_layer), TRUE);
            gimp_drawable_update(GIMP_DRAWABLE(gray_layer), x, y, width, height);

            GimpDisplay *display = gimp_display_new(gray_image);
            gimp_display_present(display);

            break;
        }
        case grayscaleOption::NewChannel: {
            // Создаем новый канал с grayscale данными
            GeglColor *gray_color = gegl_color_new("gray");

            GimpChannel *gray_channel = gimp_channel_new(image, "Grayscale",
                                                        gimp_drawable_get_width(drawable), 
                                                        gimp_drawable_get_height(drawable),
                                                        0.0, gray_color);
            
            // Вставляем канал в изображение
            gimp_image_insert_channel(image, gray_channel, NULL, 0);
        
            shadow_buffer = gimp_drawable_get_shadow_buffer(GIMP_DRAWABLE(gray_channel));
            gegl_buffer_set(shadow_buffer,
                        GEGL_RECTANGLE(x, y, width, height),
                        0, out_format, out_pixels,
                        GEGL_AUTO_ROWSTRIDE);

            gegl_free(in_pixels);
            gegl_free(out_pixels);

            g_object_unref(buffer);
            g_object_unref(shadow_buffer);
            
            gimp_drawable_merge_shadow(GIMP_DRAWABLE(gray_channel), TRUE);
            break;
        }
        case grayscaleOption::PseudoGrayscale: {

            shadow_buffer = gimp_drawable_get_shadow_buffer(drawable);
            gegl_buffer_set(shadow_buffer,
                        GEGL_RECTANGLE(x, y, width, height),
                        0, out_format, out_pixels,
                        GEGL_AUTO_ROWSTRIDE);

            gegl_free(in_pixels);
            gegl_free(out_pixels);

            g_object_unref(buffer);
            g_object_unref(shadow_buffer);
            
            gimp_drawable_merge_shadow(drawable, TRUE);
            gimp_drawable_update(drawable, x, y, width, height);
            gimp_displays_flush();
            break;
        }

        default:
            return gimp_procedure_new_return_values(procedure, GIMP_PDB_EXECUTION_ERROR, NULL);
    }    
    return gimp_procedure_new_return_values(procedure, GIMP_PDB_SUCCESS, NULL);
}


GimpValueArray* recognizing_barcode_grayscale  (GimpProcedure      *procedure,
                                                GimpRunMode         run_mode,
                                                GimpImage           *image,
                                                GimpDrawable        **drawables,
                                                GimpProcedureConfig	*config,
                                                gpointer            run_data) {

    grayscaleCfg selected_option;
    try {
        selected_option = recognizing_barcode_grayscale_ui(run_mode);
    } catch(...) {
        return gimp_procedure_new_return_values(procedure, GIMP_PDB_CANCEL, NULL);
    }

    return recognizing_barcode_grayscale_run(procedure, image, drawables, selected_option);
}
