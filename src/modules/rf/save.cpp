#include "save.h"
#include "protocols/rf_presets.h"
#include "protocols/rf_raw_capture.h"
#include <cmath>
#include <vector>

bool rf_raw_save(RawRecording recorded) {
    FS *fs = nullptr;
    if (!getFsStorage(fs) || fs == nullptr) {
        displayError("No space left on device", true);
        return false;
    }

    char filename[32];
    int index = 0;

    if (!fs->exists("/BruceRF")) {
        if (!fs->mkdir("/BruceRF")) {
            displayError("Error creating directory", true);
            return false;
        }
    }

    do { snprintf(filename, sizeof(filename), "/BruceRF/raw_%d.sub", index++); } while (fs->exists(filename));

    File file = fs->open(filename, FILE_WRITE, true);
    if (!file) {
        displayError("Error creating file", true);
        return false;
    }

    std::vector<int> pulses;
    for (size_t i = 0; i < recorded.codes.size(); ++i) {
        size_t count = recorded.codeLengths[i];
        for (size_t j = 0; j < count; ++j) {
            auto &code = recorded.codes[i][j];
            if (code.duration0 > 0) pulses.push_back(code.level0 == 1 ? (int)code.duration0 : -(int)code.duration0);
            if (code.duration1 > 0) pulses.push_back(code.level1 == 1 ? (int)code.duration1 : -(int)code.duration1);
        }
        if (i < recorded.codes.size() - 1) {
            int gapUs = (int)recorded.gaps[i] * 1000;
            if (gapUs < 1) gapUs = 1;
            pulses.push_back(-gapUs);
        }
    }

    const long frequencyHz = lroundf(recorded.frequency * 1000000.0f);
    String header = "Filetype: Flipper SubGhz RAW File\nVersion: 1\nFrequency: " + String(frequencyHz) + "\n";
    header += "Preset: " + rf_flipper_preset_name("Ook270Async") + "\n";
    header += "Protocol: RAW\n";
    header += rf_capture::rawLinesLikeRfScan(pulses).c_str();

    file.print(header);
    file.close();
    displaySuccess(filename, true);
    return true;
}
