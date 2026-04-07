#pragma once

#include "../core/Profile.h"
#include <string>

namespace pxl {

class ProfileIO {
public:
    static bool save_printer(const PrinterProfile& profile, const std::string& path);
    static bool load_printer(const std::string& path, PrinterProfile& profile);

    static bool save_material(const MaterialProfile& profile, const std::string& path);
    static bool load_material(const std::string& path, MaterialProfile& profile);

    static bool save_quality(const QualityPreset& preset, const std::string& path);
    static bool load_quality(const std::string& path, QualityPreset& preset);
};

} // namespace pxl
