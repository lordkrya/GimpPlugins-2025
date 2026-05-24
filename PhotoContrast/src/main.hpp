#ifndef DEFENDER_PHOTOCONTRAST_MAIN
#define DEFENDER_PHOTOCONTRAST_MAIN

#include <stdexcept>

#include <libgimp/gimp.h>
#include <libgimp/gimpui.h>

#include "grayscale.hpp"
#include "gaussian_blur.hpp"
#include "normalizing_the_histogram.hpp"
#include "post_processing.hpp"
#include "photo_contrast.hpp"
#include "object_search.hpp"

// Имя процедур плагина в PDB (базе процедур)
#define PLUG_IN_GRAYSCALE 		"plug-in-lordkrya-grayscale"
#define PLUG_IN_UI_GRAYSCALE 	PLUG_IN_GRAYSCALE "-UI"
#define PLUG_IN_GAUS_BLUR 		"plug-in-lordkrya-gaussian-blur"
#define PLUG_IN_UI_GAUS_BLUR 	PLUG_IN_GAUS_BLUR "-UI"
#define PLUG_IN_NORM_HIST 		"plug-in-lordkrya-normalizing-the-histogram"
#define PLUG_IN_UI_NORM_HIST 	PLUG_IN_NORM_HIST "-UI"
#define PLUG_IN_POST_PROC 		"plug-in-lordkrya-post-processing"
#define PLUG_IN_UI_POST_PROC 	PLUG_IN_POST_PROC "-UI"
#define PLUG_IN_PHOTO_CON 		"plug-in-lordkrya-photo-contrast"
#define PLUG_IN_UI_PHOTO_CON 	PLUG_IN_PHOTO_CON "-UI"
#define PLUG_IN_OBJ_SEARCH 		"plug-in-lordkrya-object-search"
#define PLUG_IN_UI_OBJ_SEARCH 	PLUG_IN_OBJ_SEARCH "-UI"

// Клавная структура плагина. Один экземпляр на весь плагин
struct _PhotoContrast {
	GimpPlugIn parent_instance;
};

// Создание экземпляра GObject
#define PHOTO_CONTRAST_TYPE (photo_contrast_get_type())
// Объявление зависимостей GObject от "_" + "PhotoContrast" класса,
// а также зависимостей класса от родительского GimpPlugIn,
// и объявление namespace photo_contrast.
G_DECLARE_FINAL_TYPE (PhotoContrast, photo_contrast, PHOTO_CONTRAST,, GimpPlugIn)

// Объявление обязательных функций плагина
GList* 			photo_contrast_query_procedures (GimpPlugIn         *plug_in);

GimpProcedure* 	photo_contrast_create_procedure (GimpPlugIn         *plug_in,
														const gchar         *name);

#endif
