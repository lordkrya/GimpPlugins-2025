#ifndef DEFENDER_MAIN
#define DEFENDER_MAIN

#include <stdexcept>

#include <libgimp/gimp.h>
#include <libgimp/gimpui.h>

#include "grayscale.hpp"
#include "ScharrOperator.hpp"
#include "contrastMatrixAnalyzer.hpp"
#include "barCode.hpp"


// Имя процедур плагина в PDB (базе процедур)
#define PLUG_IN_GRAYSCALE 		"plug-in-lordkrya-grayscale-2"
#define PLUG_IN_UI_GRAYSCALE 	PLUG_IN_GRAYSCALE "-UI"
#define PLUG_IN_SCHARR   		"plug-in-lordkrya-scharr-operator"
#define PLUG_IN_UI_SCHARR    	PLUG_IN_GRAYSCALE "-UI"
#define PLUG_IN_CONTRAST_MATRIX_ANALYZER 		"plug-in-lordkrya-contrast-matrix-analyzer"
#define PLUG_IN_UI_CONTRAST_MATRIX_ANALYZER 	PLUG_IN_GRAYSCALE "-UI"
#define PLUG_IN_BAR_CODE 		"plug-in-lordkrya-bar-code"
#define PLUG_IN_UI_BAR_CODE 	PLUG_IN_GRAYSCALE "-UI"


// Клавная структура плагина. Один экземпляр на весь плагин
struct _RecognizingBarcode {
	GimpPlugIn parent_instance;
};

// Создание экземпляра GObject
#define RECOGNIZING_BARCODE_TYPE (recognizing_barcode_get_type())
// Объявление зависимостей GObject от "_" + "RecognizingBarcode" класса,
// а также зависимостей класса от родительского GimpPlugIn,
// и объявление namespace recognizing_barcode.
G_DECLARE_FINAL_TYPE (RecognizingBarcode, recognizing_barcode, RECOGNIZING_BARCODE,, GimpPlugIn)

// Объявление обязательных функций плагина
GList* 			recognizing_barcode_query_procedures (GimpPlugIn         *plug_in);

GimpProcedure* 	recognizing_barcode_create_procedure (GimpPlugIn         *plug_in,
													const gchar         *name);

#endif
