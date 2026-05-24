#include "main.hpp"

// Реализация зависимостей описываемых G_DECLARE_FINAL_TYPE
G_DEFINE_TYPE (RecognizingBarcode, recognizing_barcode, GIMP_TYPE_PLUG_IN)

// Регистрации типа _RecognizingBarcode и условно виртуальных функций. 
// GIMP_PLUG_IN_CLASS(klass) - dyn.cast к родительскому классу.
// Классы типа: RecognizingBarcodeClass - описывают динамические зависимости, они являются глобальными и едиными экземплярами. 
// Структура описывающая класс: RecognizingBarcodeClass. Такова судьба пишущих на C и пытающихся в ООП
// Могут существовать даже без экземпляров RecognizingBarcodeClass, т.к. не реализовывают его.
static void recognizing_barcode_class_init (RecognizingBarcodeClass *klass) {
	GimpPlugInClass* plug_in_class = GIMP_PLUG_IN_CLASS (klass);

	plug_in_class->query_procedures = recognizing_barcode_query_procedures;
	plug_in_class->create_procedure = recognizing_barcode_create_procedure;
}

// Конструктор RecognizingBarcode, он очевидно пустой, т.к. нет кастомных полей
static void recognizing_barcode_init (RecognizingBarcode *hello_world) {}

// Получение процедур плагина
GList* recognizing_barcode_query_procedures (GimpPlugIn *plug_in) {
    GList *procedures = NULL;
    
    procedures = g_list_append (procedures, g_strdup (PLUG_IN_GRAYSCALE));
	procedures = g_list_append (procedures, g_strdup (PLUG_IN_SCHARR));
	procedures = g_list_append (procedures, g_strdup (PLUG_IN_CONTRAST_MATRIX_ANALYZER));
	procedures = g_list_append (procedures, g_strdup (PLUG_IN_BAR_CODE));
    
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
GimpProcedure* recognizing_barcode_create_procedure (GimpPlugIn  *plug_in, const gchar *name) {
	GimpProcedure *procedure = NULL;

    if (g_strcmp0 (name, PLUG_IN_GRAYSCALE) == 0) {
        procedure = gimp_image_procedure_new (plug_in, name,
                                              GIMP_PDB_PROC_TYPE_PLUGIN,
                                              recognizing_barcode_grayscale, NULL, NULL);
        gimp_procedure_set_menu_label (procedure, "Grayscale");
        gimp_procedure_add_menu_path (procedure, "<Image>/Filters/Plugins/RecCode");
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
    else if (g_strcmp0 (name, PLUG_IN_SCHARR) == 0) {
        procedure = gimp_image_procedure_new (plug_in, name,
                                              GIMP_PDB_PROC_TYPE_PLUGIN,
                                              recognizing_barcode_scharr_op, NULL, NULL);
        gimp_procedure_set_menu_label (procedure, "Scharr Operator");
        gimp_procedure_add_menu_path (procedure, "<Image>/Filters/Plugins/RecCode");
		gimp_procedure_set_sensitivity_mask (procedure, GIMP_PROCEDURE_SENSITIVE_DRAWABLE);
		gimp_procedure_set_image_types (procedure, "RGB*, GRAY*");
		gimp_procedure_set_documentation (procedure,
										"Implements Scharr Operator",
										"",
										name);
		gimp_procedure_set_attribution (procedure,
										"lordkrya",
										"BlaBlaBla Copyright",
										"2025");
    }
    else if (g_strcmp0 (name, PLUG_IN_CONTRAST_MATRIX_ANALYZER) == 0) {
        procedure = gimp_image_procedure_new (plug_in, name,
                                              GIMP_PDB_PROC_TYPE_PLUGIN,
                                              recognizing_barcode_contrast_matrix_analyzer, NULL, NULL);
        gimp_procedure_set_menu_label (procedure, "Contrast matrix analyzer");
        gimp_procedure_add_menu_path (procedure, "<Image>/Filters/Plugins/RecCode");
		gimp_procedure_set_sensitivity_mask (procedure, GIMP_PROCEDURE_SENSITIVE_DRAWABLE);
		gimp_procedure_set_image_types (procedure, "GRAY*");
		gimp_procedure_set_documentation (procedure,
										"Generating a matrix of threshold pixels",
										"", 
										name);
		gimp_procedure_set_attribution (procedure,
										"lordkrya",
										"BlaBlaBla Copyright",
										"2025");
    }
    else if (g_strcmp0 (name, PLUG_IN_BAR_CODE) == 0) {
        procedure = gimp_image_procedure_new (plug_in, name,
                                              GIMP_PDB_PROC_TYPE_PLUGIN,
                                              recognizing_barcode_bar_code, NULL, NULL);
        gimp_procedure_set_menu_label (procedure, "Bar code analyzer");
        gimp_procedure_add_menu_path (procedure, "<Image>/Filters/Plugins/RecCode");
		gimp_procedure_set_sensitivity_mask (procedure, GIMP_PROCEDURE_SENSITIVE_DRAWABLE);
		gimp_procedure_set_image_types (procedure, "RGB*, GRAY*");
		gimp_procedure_set_documentation (procedure,
										"...",
										"", 
										name);
		gimp_procedure_set_attribution (procedure,
										"lordkrya",
										"BlaBlaBla Copyright",
										"2025");
    }
    // else if (g_strcmp0 (name, PLUG_IN_PHOTO_CON) == 0) {
    //     procedure = gimp_image_procedure_new (plug_in, name,
    //                                           GIMP_PDB_PROC_TYPE_PLUGIN,
    //                                           photo_contrast_photo_contrast, NULL, NULL);
    //     gimp_procedure_set_menu_label (procedure, "Photo contrast");
    //     gimp_procedure_add_menu_path (procedure, "<Image>/Filters/Plugins");
	// 	gimp_procedure_set_sensitivity_mask (procedure, GIMP_PROCEDURE_SENSITIVE_DRAWABLE);
	// 	gimp_procedure_set_image_types (procedure, "RGB*, GRAY*");
	// 	gimp_procedure_set_documentation (procedure,
	// 									"Using the Laplace operator",
	// 									"Can choose an approximation of 4 orders.", 
	// 									name);
	// 	gimp_procedure_set_attribution (procedure,
	// 									"lordkrya",
	// 									"BlaBlaBla Copyright",
	// 									"2025");
    // }
	// else if (g_strcmp0 (name, PLUG_IN_OBJ_SEARCH) == 0) {
    //     procedure = gimp_image_procedure_new (plug_in, name,
    //                                           GIMP_PDB_PROC_TYPE_PLUGIN,
    //                                           photo_contrast_object_search, NULL, NULL);
    //     gimp_procedure_set_menu_label (procedure, "Object search");
    //     gimp_procedure_add_menu_path (procedure, "<Image>/Filters/Plugins");
	// 	gimp_procedure_set_sensitivity_mask (procedure, GIMP_PROCEDURE_SENSITIVE_DRAWABLE);
	// 	gimp_procedure_set_image_types (procedure, "RGB*, GRAY*");
	// 	gimp_procedure_set_documentation (procedure,
	// 									"Selecting borders/contours based on conditions",
	// 									"Should be used only after photo-contrast", 
	// 									name);
	// 	gimp_procedure_set_attribution (procedure,
	// 									"lordkrya",
	// 									"BlaBlaBla Copyright",
	// 									"2025");
    // }

  	return procedure;
}

// Генерируем main, всё-таки где-то static функции надо использовать?)
GIMP_MAIN (RECOGNIZING_BARCODE_TYPE)
