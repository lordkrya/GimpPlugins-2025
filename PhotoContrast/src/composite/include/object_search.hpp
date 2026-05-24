#ifndef DEFENDEF_PHOTOCONTRAST_OBJECT_SEARCH
#define DEFENDEF_PHOTOCONTRAST_OBJECT_SEARCH

#include <functional>
#include <unordered_set>
#include <memory>
#include <vector>
#include <stdexcept>

#include <libgimp/gimp.h>
#include <libgimp/gimpui.h>

#include "main.hpp"

namespace photo_contrast {


class PhotoObject {
    public:
        ~PhotoObject() = default;
        PhotoObject() = default;
        PhotoObject(const PhotoObject& opt) = default;
        PhotoObject(PhotoObject&& opt) = default;

        PhotoObject(size_t count, std::pair<size_t, size_t> zero, size_t idGroup) {
            countPixels = count;
            pixelZero = zero;
            group = std::unordered_set<size_t>({idGroup});
        }

        friend void swap(PhotoObject& first, PhotoObject& second) noexcept;

        PhotoObject& operator = (const PhotoObject& opt) {
            PhotoObject tmp(opt);
            swap(*this, tmp);
            return *this;
        }
        PhotoObject& operator = (PhotoObject&& opt) noexcept {
            swap(*this, opt);
            return *this;
        }

        size_t countPixels = 0;
        std::pair<size_t, size_t> pixelZero = {0, 0};
        std::unordered_set<size_t> group = {};
};

inline void swap(PhotoObject& first, PhotoObject& second) noexcept {
    using std::swap;
    swap(first.countPixels, second.countPixels);
    swap(first.pixelZero, second.pixelZero);
    swap(first.group, second.group);
}


bool allChannel(float* ptr, size_t count, float threshold);

bool maxChannel(float* ptr, size_t count, float threshold);

bool euclideanNorm(float* ptr, size_t count, float threshold);

bool luminance(float* ptr, size_t count, float threshold);


struct ObjectSearchCfg {
    public:
        ~ObjectSearchCfg() = default;
        ObjectSearchCfg() = default;
        ObjectSearchCfg(const ObjectSearchCfg& opt) = default;
        ObjectSearchCfg(ObjectSearchCfg&& opt) = default;

        friend void swap(ObjectSearchCfg& first, ObjectSearchCfg& second) noexcept;

        ObjectSearchCfg& operator = (const ObjectSearchCfg& opt) {
            ObjectSearchCfg tmp(opt);
            swap(*this, tmp);
            return *this;
        }
        ObjectSearchCfg& operator = (ObjectSearchCfg&& opt) noexcept {
            swap(*this, opt);
            return *this;
        }

        size_t maxSize = 250;
        size_t minSize = 25;
        
        float threshold = 0.5f;
        std::function<bool(float*, size_t, float)> funcThreshold = maxChannel;
};

inline void swap(ObjectSearchCfg& first, ObjectSearchCfg& second) noexcept {
    using std::swap;
    swap(first.maxSize, second.maxSize);
    swap(first.minSize, second.minSize);
    swap(first.threshold, second.threshold);
    swap(first.funcThreshold, second.funcThreshold);
}

}

using namespace photo_contrast;

GimpValueArray* photo_contrast_object_search_run   (GimpProcedure *procedure,
                                                    GimpImage *image,
                                                    GimpDrawable **drawables,
                                                    ObjectSearchCfg &cfg);

GimpValueArray* photo_contrast_object_search	(GimpProcedure *procedure,
												GimpRunMode run_mode,
												GimpImage *image,
												GimpDrawable **drawables,
												GimpProcedureConfig *config,
												gpointer run_data);

#endif
