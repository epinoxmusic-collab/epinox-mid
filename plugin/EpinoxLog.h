// EPINOX MIDI - log de diagnostico (so texto, ate ~200 KB). Fica em
// Windows: %APPDATA%\Epinox\epinox-log.txt   Mac: ~/Library/Application Support/Epinox/epinox-log.txt
// Nunca e chamado da thread de audio.
#pragma once
#include <juce_core/juce_core.h>

namespace epinox_log {
inline juce::File file() {
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Epinox").getChildFile("epinox-log.txt");
}
inline void write(const juce::String& msg) {
    try {
        static juce::CriticalSection cs;
        const juce::ScopedLock sl(cs);
        const auto f = file();
        if (f.getSize() > 200 * 1024) f.deleteFile();
        f.getParentDirectory().createDirectory();
        f.appendText(juce::Time::getCurrentTime().formatted("%Y-%m-%d %H:%M:%S") + "  " + msg + "\n");
    } catch (...) {
    }
}
}  // namespace epinox_log
