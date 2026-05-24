#include "main.hpp"

// Реализация зависимостей описываемых G_DECLARE_FINAL_TYPE
G_DEFINE_TYPE (PhotoContrast, photo_contrast, GIMP_TYPE_PLUG_IN)

// Регистрации типа _PhotoContrast и условно виртуальных функций. 
// GIMP_PLUG_IN_CLASS(klass) - dyn.cast к родительскому классу.
// Классы типа: PhotoContrastClass - описывают динамические зависимости, они являются глобальными и едиными экземплярами. 
// Структура описывающая класс: PhotoContrastClass. Такова судьба пишущих на C и пытающихся в ООП
// Могут существовать даже без экземпляров PhotoContrast, т.к. не реализовывают его.
static void photo_contrast_class_init (PhotoContrastClass *klass) {
	GimpPlugInClass* plug_in_class = GIMP_PLUG_IN_CLASS (klass);

	plug_in_class->query_procedures = photo_contrast_query_procedures;
	plug_in_class->create_procedure = photo_contrast_create_procedure;
}

// Конструктор PhotoContrast, он очевидно пустой, т.к. нет кастомных полей
static void photo_contrast_init (PhotoContrast *hello_world) {}

// Получение процедур плагина
GList* photo_contrast_query_procedures (GimpPlugIn *plug_in) {
    GList *procedures = NULL;
    
    procedures = g_list_append (procedures, g_strdup (PLUG_IN_GRAYSCALE));
    procedures = g_list_append (procedures, g_strdup (PLUG_IN_GAUS_BLUR));
    procedures = g_list_append (procedures, g_strdup (PLUG_IN_NORM_HIST));
    procedures = g_list_append (procedures, g_strdup (PLUG_IN_POST_PROC));
    procedures = g_list_append (procedures, g_strdup (PLUG_IN_PHOTO_CON));
	procedures = g_list_append (procedures, g_strdup (PLUG_IN_OBJ_SEARCH));
    
    return procedures;
}

// Немного из документации, флаги для маски чувствительности:
// GIMP_PROCEDURE_SENSITIVE_DRAWABLE - доступен когда есть активный слой/канал
// GIMP_PROCEDURE_SENSITIVE_LAYER_MASK - доступен когда есть маска слоя
// GIMP_PROCEDURE_SENSITIVE_SELECTION - доступен когда есть выделение
// GIMP_PROCEDURE_SENSITIVE_COLOR - доступен когда есть цвет
// GIMP_PROCEDURE_SENSITIVE_NO_IMAGE - доступен даже без открытого изображения

// О существующих типах хранения изображения:
// "RGB" - цветное изображение | "RGBA" - RGB с альфа-каналом
// "GRAY" - черно-белое | "GRAYA" - градации серого с альфа-каналом

// Регистрация процедур
GimpProcedure* photo_contrast_create_procedure (GimpPlugIn  *plug_in, const gchar *name) {
	GimpProcedure *procedure = NULL;

    if (g_strcmp0 (name, PLUG_IN_GRAYSCALE) == 0) {
        procedure = gimp_image_procedure_new (plug_in, name,
                                              GIMP_PDB_PROC_TYPE_PLUGIN,
                                              photo_contrast_grayscale, NULL, NULL);
        gimp_procedure_set_menu_label (procedure, "Grayscale");
        gimp_procedure_add_menu_path (procedure, "<Image>/Filters/Plugins/PhCon");
		gimp_procedure_set_sensitivity_mask (procedure, GIMP_PROCEDURE_SENSITIVE_DRAWABLE);
		gimp_procedure_set_image_types (procedure, "RGB*");
		gimp_procedure_set_documentation (procedure,
										"Converts an image to grayscale format",
										"Can choose the way to present the result.", 
										name);
		gimp_procedure_set_attribution (procedure,
										"lordkrya",
										"BlaBlaBla Copyright",
										"2025");
    }
    else if (g_strcmp0 (name, PLUG_IN_GAUS_BLUR) == 0) {
        procedure = gimp_image_procedure_new (plug_in, name,
                                              GIMP_PDB_PROC_TYPE_PLUGIN,
                                              photo_contrast_gaussian_blur, NULL, NULL);
        gimp_procedure_set_menu_label (procedure, "Gaussian blur");
        gimp_procedure_add_menu_path (procedure, "<Image>/Filters/Plugins/PhCon");
		gimp_procedure_set_sensitivity_mask (procedure, GIMP_PROCEDURE_SENSITIVE_DRAWABLE);
		gimp_procedure_set_image_types (procedure, "RGB*, GRAY*");
		gimp_procedure_set_documentation (procedure,
										"Implements Gaussian blur",
										"Can choose the radius and sigma", 
										name);
		gimp_procedure_set_attribution (procedure,
										"lordkrya",
										"BlaBlaBla Copyright",
										"2025");
    }
    else if (g_strcmp0 (name, PLUG_IN_NORM_HIST) == 0) {
        procedure = gimp_image_procedure_new (plug_in, name,
                                              GIMP_PDB_PROC_TYPE_PLUGIN,
                                              photo_contrast_normalizing_the_histogram, NULL, NULL);
        gimp_procedure_set_menu_label (procedure, "Normalize histogram");
        gimp_procedure_add_menu_path (procedure, "<Image>/Filters/Plugins/PhCon");
		gimp_procedure_set_sensitivity_mask (procedure, GIMP_PROCEDURE_SENSITIVE_DRAWABLE);
		gimp_procedure_set_image_types (procedure, "RGB*, GRAY*");
		gimp_procedure_set_documentation (procedure,
										"Normalizing the histogram",
										"Can choose normalization curves and clipping", 
										name);
		gimp_procedure_set_attribution (procedure,
										"lordkrya",
										"BlaBlaBla Copyright",
										"2025");
    }
    else if (g_strcmp0 (name, PLUG_IN_POST_PROC) == 0) {
        procedure = gimp_image_procedure_new (plug_in, name,
                                              GIMP_PDB_PROC_TYPE_PLUGIN,
                                              photo_contrast_post_processing, NULL, NULL);
        gimp_procedure_set_menu_label (procedure, "Post processing");
        gimp_procedure_add_menu_path (procedure, "<Image>/Filters/Plugins/PhCon");
		gimp_procedure_set_sensitivity_mask (procedure, GIMP_PROCEDURE_SENSITIVE_DRAWABLE);
		gimp_procedure_set_image_types (procedure, "RGB*, GRAY*");
		gimp_procedure_set_documentation (procedure,
										"Morphological operations",
										"Can choose a specific operation and radius.", 
										name);
		gimp_procedure_set_attribution (procedure,
										"lordkrya",
										"BlaBlaBla Copyright",
										"2025");
    }
    else if (g_strcmp0 (name, PLUG_IN_PHOTO_CON) == 0) {
        procedure = gimp_image_procedure_new (plug_in, name,
                                              GIMP_PDB_PROC_TYPE_PLUGIN,
                                              photo_contrast_photo_contrast, NULL, NULL);
        gimp_procedure_set_menu_label (procedure, "Photo contrast");
        gimp_procedure_add_menu_path (procedure, "<Image>/Filters/Plugins/PhCon");
		gimp_procedure_set_sensitivity_mask (procedure, GIMP_PROCEDURE_SENSITIVE_DRAWABLE);
		gimp_procedure_set_image_types (procedure, "RGB*, GRAY*");
		gimp_procedure_set_documentation (procedure,
										"Using the Laplace operator",
										"Can choose an approximation of 4 orders.", 
										name);
		gimp_procedure_set_attribution (procedure,
										"lordkrya",
										"BlaBlaBla Copyright",
										"2025");
    }
	else if (g_strcmp0 (name, PLUG_IN_OBJ_SEARCH) == 0) {
        procedure = gimp_image_procedure_new (plug_in, name,
                                              GIMP_PDB_PROC_TYPE_PLUGIN,
                                              photo_contrast_object_search, NULL, NULL);
        gimp_procedure_set_menu_label (procedure, "Object search");
        gimp_procedure_add_menu_path (procedure, "<Image>/Filters/Plugins/PhCon");
		gimp_procedure_set_sensitivity_mask (procedure, GIMP_PROCEDURE_SENSITIVE_DRAWABLE);
		gimp_procedure_set_image_types (procedure, "RGB*, GRAY*");
		gimp_procedure_set_documentation (procedure,
										"Selecting borders/contours based on conditions",
										"Should be used only after photo-contrast", 
										name);
		gimp_procedure_set_attribution (procedure,
										"lordkrya",
										"BlaBlaBla Copyright",
										"2025");
    }

  	return procedure;
}

// Генерируем main, всё-таки где-то static функции надо использовать?)
GIMP_MAIN (PHOTO_CONTRAST_TYPE)
