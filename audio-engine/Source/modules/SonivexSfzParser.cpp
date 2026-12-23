#include "SonivexSfzParser.h"
#include <cmath>\n#include <cerrno>\n#include <cstdlib>

namespace
{
struct Opcodes
{
    juce::StringPairArray values;
    void merge(const Opcodes& other)
    {
        for (int i = 0; i < other.values.size(); ++i)
            values.set(other.values.getAllKeys()[i], other.values.getAllValues()[i]);
    }
};

bool parseInteger(const juce::String& value, int& result)
{
    const auto text = value.trim();
    if (text.isEmpty()) return false;
    const int firstDigit = text[0] == '-' ? 1 : 0;
    if (firstDigit == text.length()) return false;
    for (int i = firstDigit; i < text.length(); ++i)
        if (text[i] < '0' || text[i] > '9') return false;
    result = text.getIntValue();
    return true;
}

bool parseFloat(const juce::String& value, float& result)
{
    const auto text = value.trim().toStdString();
    if (text.empty()) return false;
    char* end = nullptr;
    errno = 0;
    const float parsed = std::strtof(text.c_str(), &end);
    if (end == text.c_str() || *end != '\\0' || errno == ERANGE || !std::isfinite(parsed))
        return false;
    result = parsed;
    return true;
}

int parseKey(const juce::String& value, int fallback)
{
    int numeric = 0;
    if (parseInteger(value, numeric)) return juce::jlimit(0, 127, numeric);
    const auto key = value.trim().toLowerCase();
    if (key.length() < 2) return fallback;
    static const char* names[] = { "c", "cs", "d", "ds", "e", "f", "fs", "g", "gs", "a", "as", "b" };
    const int digit = key.indexOfAnyOf("0123456789");
    if (digit <= 0) return fallback;
    const juce::String pitch = key.substring(0, digit);
    const juce::String octaveText = key.substring(digit);
    if (pitch.isEmpty() || octaveText.isEmpty()) return fallback;
    int semitone = -1;
    for (int i = 0; i < 12; ++i) if (pitch == names[i]) semitone = i;
    if (semitone < 0) return fallback;
    bool ok = false;
    const int octave = octaveText.getIntValue();
    ok = octaveText == juce::String(octave);
    return ok ? juce::jlimit(0, 127, (octave + 1) * 12 + semitone) : fallback;
}

void parseOpcodeLine(const juce::String& line, Opcodes& target)
{
    juce::StringArray tokens;
    tokens.addTokens(line, " \t", "");
    for (const auto& token : tokens)
    {
        const int equals = token.indexOfChar('=');
        if (equals <= 0) continue;
        target.values.set(token.substring(0, equals).trim().toLowerCase(),
                          token.substring(equals + 1).trim().unquoted());
    }
}

void applyRegion(const Opcodes& opcodes, const juce::File& sfzFile,
                 sonivex::SfzParseResult& result, int lineNumber)
{
    const auto samplePath = opcodes.values.getValue("sample", {});
    if (samplePath.isEmpty())
    {
        result.warnings.add("Region at line " + juce::String(lineNumber) + " has no sample opcode and was skipped.");
        return;
    }

    sonivex::SfzRegion region;
    const auto sampleFile = juce::File::isAbsolutePath(samplePath)
        ? juce::File(samplePath) : sfzFile.getParentDirectory().getChildFile(samplePath);
    region.sampleFile = sampleFile;

    const auto get = [&opcodes](const juce::String& key, const juce::String& fallback)
    { return opcodes.values.getValue(key, fallback); };

    region.lowKey = parseKey(get("lokey", get("key", "0")), 0);
    region.highKey = parseKey(get("hikey", get("key", "127")), 127);
    region.rootKey = parseKey(get("pitch_keycenter", get("key", "60")), 60);
    int value = 0;
    if (parseInteger(get("lovel", "1"), value)) region.lowVelocity = juce::jlimit(1, 127, value);
    if (parseInteger(get("hivel", "127"), value)) region.highVelocity = juce::jlimit(1, 127, value);
    if (parseInteger(get("loop_start", "0"), value)) region.loopStart = juce::jmax(0, value);
    if (parseInteger(get("loop_end", "0"), value)) region.loopEnd = juce::jmax(0, value);

    parseFloat(get("volume", "0"), region.volumeDb);
    parseFloat(get("pan", "0"), region.pan);
    parseFloat(get("ampeg_attack", "0.005"), region.attackSeconds);
    parseFloat(get("ampeg_release", "0.12"), region.releaseSeconds);
    region.pan = juce::jlimit(-100.0f, 100.0f, region.pan);
    region.attackSeconds = juce::jlimit(0.0f, 30.0f, region.attackSeconds);
    region.releaseSeconds = juce::jlimit(0.0f, 60.0f, region.releaseSeconds);
    region.loopEnabled = get("loop_mode", "no_loop").contains("loop") && get("loop_mode", "no_loop") != "no_loop";

    if (region.lowKey > region.highKey || region.lowVelocity > region.highVelocity)
    {
        result.warnings.add("Invalid key/velocity range at line " + juce::String(lineNumber) + "; region skipped.");
        return;
    }
    if (region.loopEnabled && region.loopEnd > 0 && region.loopEnd <= region.loopStart)
    {
        result.warnings.add("Invalid loop points at line " + juce::String(lineNumber) + "; looping disabled.");
        region.loopEnabled = false;
    }
    result.regions.push_back(std::move(region));
}
}

namespace sonivex
{
SfzParseResult SonivexSfzParser::parseText(const juce::String& source, const juce::File& sfzFile)
{
    SfzParseResult result;
    Opcodes global, group, region;
    bool inRegion = false;
    bool inGroup = false;
    int lineNumber = 0;
    juce::StringArray lines;
    lines.addLines(source);

    for (auto line : lines)
    {
        ++lineNumber;
        line = line.trim();
        if (line.isEmpty() || line.startsWith("//")) continue;
        const int comment = line.indexOf("//");
        if (comment >= 0) line = line.substring(0, comment).trim();
        if (line.isEmpty()) continue;

        if (line.startsWith("<") && line.contains(">"))
        {
            const auto section = line.fromFirstOccurrenceOf("<", false, false)
                                     .upToFirstOccurrenceOf(">", false, false).trim().toLowerCase();
            if (section == "region")
            {
                if (inRegion)
                {
                    Opcodes combined = global;
                    combined.merge(group);
                    combined.merge(region);
                    applyRegion(combined, sfzFile, result, lineNumber);
                }
                region = {};
                inRegion = true;
                inGroup = false;
            }
            else if (section == "group")
            {
                if (inRegion)
                {
                    Opcodes combined = global;
                    combined.merge(group);
                    combined.merge(region);
                    applyRegion(combined, sfzFile, result, lineNumber);
                    region = {};
                    inRegion = false;
                }
                group = {};
                inGroup = true;
            }
            else if (section == "global")
            {
                if (inRegion)
                {
                    Opcodes combined = global;
                    combined.merge(group);
                    combined.merge(region);
                    applyRegion(combined, sfzFile, result, lineNumber);
                    region = {};
                    inRegion = false;
                }
                // A new global section starts a fresh inheritance chain.
                group = {};
                inGroup = false;
            }
            else if (section != "control" && section != "header")
                result.warnings.add("Unsupported SFZ section <" + section + "> at line " + juce::String(lineNumber) + ".");
            line = line.fromFirstOccurrenceOf(">", false, false).trim();
        }

        if (line.isNotEmpty())
        {
            if (inRegion) parseOpcodeLine(line, region);
            else if (inGroup) parseOpcodeLine(line, group);
            else parseOpcodeLine(line, global);
        }
    }

    if (inRegion)
    {
        Opcodes combined = global;
        combined.merge(group);
        combined.merge(region);
        applyRegion(combined, sfzFile, result, lineNumber);
    }

    if (result.regions.empty() && result.error.isEmpty())
        result.error = "No playable <region> with a sample opcode was found.";
    return result;
}
}
