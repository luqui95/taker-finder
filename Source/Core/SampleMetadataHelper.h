#pragma once

#include "SampleItem.h"
#include "SearchFilter.h"

namespace taker
{

struct SampleMetadataHelper
{
    static const juce::StringArray& knownInstruments()
    {
        static const juce::StringArray items {
            "Drums", "Kick", "Snare", "HiHat", "808", "Bass", "Synth", "Piano", "Keys", "Guitar", "Vocal", "Pad", "Lead", "FX"
        };
        return items;
    }

    static const juce::StringArray& knownSampleTypes()
    {
        static const juce::StringArray items {
            "Loops", "Melodies", "Vocals", "One-Shots", "FX"
        };
        return items;
    }

    static const juce::StringArray& knownCategories()
    {
        static const juce::StringArray items {
            "Trap", "HipHop", "LoFi", "Drill", "House", "Techno", "RnB", "Pop", "Ambient", "Cinematic"
        };
        return items;
    }

    static int extractBpmFromText(const juce::String& text)
    {
        const auto tokens = juce::StringArray::fromTokens(text, " _-()[]{},;:/", "");
        for (int i = 0; i < tokens.size(); ++i)
        {
            const auto token = tokens[i].toLowerCase();
            if (token.endsWith("bpm"))
            {
                const int val = token.dropLastCharacters(3).getIntValue();
                if (val >= 40 && val <= 250)
                    return val;
            }
            if (token == "bpm" && i > 0)
            {
                const int val = tokens[i - 1].getIntValue();
                if (val >= 40 && val <= 250)
                    return val;
            }
        }
        return 0;
    }

    static juce::String extractKeyFromText(const juce::String& text)
    {
        const auto tokens = juce::StringArray::fromTokens(text, " _-()[]{},;:/", "");
        static const juce::StringArray keys {
            "C", "C#", "Db", "D", "D#", "Eb", "E", "F", "F#", "Gb", "G", "G#", "Ab", "A", "A#", "Bb", "B"
        };

        for (int i = 0; i < tokens.size(); ++i)
        {
            const auto lower = tokens[i].toLowerCase();
            for (const auto& k : keys)
            {
                const auto kl = k.toLowerCase();
                if (lower == kl + "min" || lower == kl + "m" || lower == kl + "minor")
                    return k + " Minor";
                if (lower == kl + "maj" || lower == kl + "major")
                    return k + " Major";
                if (lower == kl && i + 1 < tokens.size())
                {
                    const auto next = tokens[i + 1].toLowerCase();
                    if (next == "min" || next == "minor")
                        return k + " Minor";
                    if (next == "maj" || next == "major")
                        return k + " Major";
                }
            }
        }
        return "--";
    }

    static juce::String extractTokenMatch(const juce::String& text, const juce::StringArray& candidates)
    {
        const auto lower = text.toLowerCase();
        for (const auto& candidate : candidates)
        {
            if (lower.contains(candidate.toLowerCase()))
                return candidate;
        }
        return "--";
    }

    static juce::String extractSampleTypeFromText(const juce::String& text)
    {
        const auto lower = text.toLowerCase();
        if (lower.contains("loop")) return "Loops";
        if (lower.contains("melod") || lower.contains("chord") || lower.contains("arp")) return "Melodies";
        if (lower.contains("vocal") || lower.contains("acapella") || lower.contains("voice") || lower.contains("sing")) return "Vocals";
        if (lower.contains("one-shot") || lower.contains("oneshot") || lower.contains("one shot") || lower.contains("hit") || lower.contains("stab")) return "One-Shots";
        if (lower.contains("fx") || lower.contains("sfx") || lower.contains("riser") || lower.contains("whoosh") || lower.contains("impact")) return "FX";
        return "--";
    }

    static juce::String sanitizeFilename(const juce::String& raw)
    {
        juce::String cleaned = juce::File::createLegalFileName(raw).trim();
        cleaned = cleaned.replaceCharacter(' ', '_');
        while (cleaned.contains("__"))
            cleaned = cleaned.replace("__", "_");
        if (cleaned.length() > 72)
            cleaned = cleaned.substring(0, 72);
        return cleaned.isNotEmpty() ? cleaned : "sample";
    }

    static juce::String stripHtmlTags(const juce::String& html)
    {
        juce::String out;
        bool inTag = false;
        for (int i = 0; i < html.length(); ++i)
        {
            const auto ch = html[i];
            if (ch == '<') { inTag = true; continue; }
            if (ch == '>') { inTag = false; continue; }
            if (!inTag) out += ch;
        }
        return out.replace("&amp;", "&").replace("&quot;", "\"").replace("&#039;", "'").trim();
    }

    static juce::String buildCombinedSearchQuery(const SearchFilter& filter)
    {
        juce::StringArray parts;
        if (filter.queryText.trim().isNotEmpty())
            parts.add(filter.queryText.trim());
        if (filter.instrument != "All")
            parts.add(filter.instrument);
        if (filter.sampleType != "All")
        {
            if (filter.sampleType == "Loops") parts.add("loop");
            else if (filter.sampleType == "Melodies") parts.add("melody");
            else if (filter.sampleType == "Vocals") parts.add("vocal");
            else if (filter.sampleType == "One-Shots") parts.add("one shot");
            else parts.add(filter.sampleType);
        }
        if (filter.category != "All")
            parts.add(filter.category);

        if (parts.isEmpty())
            return "loop";
        return parts.joinIntoString(" ");
    }

    static bool matchesFilter(const SampleItem& item, const SearchFilter& filter, bool enforceTextMatch = true)
    {
        if (enforceTextMatch && filter.queryText.trim().isNotEmpty())
        {
            const auto q = filter.queryText.trim().toLowerCase();
            const bool matchText = item.title.toLowerCase().contains(q)
                                || item.author.toLowerCase().contains(q)
                                || item.instrument.toLowerCase().contains(q)
                                || item.sampleType.toLowerCase().contains(q)
                                || item.category.toLowerCase().contains(q)
                                || item.musicalKey.toLowerCase().contains(q);
            if (!matchText)
                return false;
        }

        if (filter.musicalKey != "All" && !item.musicalKey.equalsIgnoreCase(filter.musicalKey))
            return false;

        if (filter.hasActiveBpmFilter())
        {
            if (item.bpm <= 0 || item.bpm < filter.minBpm || item.bpm > filter.maxBpm)
                return false;
        }

        if (filter.instrument != "All")
        {
            const bool instMatch = item.instrument.equalsIgnoreCase(filter.instrument)
                                || item.title.toLowerCase().contains(filter.instrument.toLowerCase());
            if (!instMatch)
                return false;
        }

        if (filter.sampleType != "All")
        {
            const bool typeMatch = item.sampleType.equalsIgnoreCase(filter.sampleType);
            if (!typeMatch)
                return false;
        }

        if (filter.category != "All")
        {
            const bool catMatch = item.category.equalsIgnoreCase(filter.category)
                               || item.title.toLowerCase().contains(filter.category.toLowerCase());
            if (!catMatch)
                return false;
        }

        return true;
    }

    static juce::File resolveCacheFilePath(const juce::File& cacheRoot, const SampleItem& item)
    {
        const auto sourceFolder = cacheRoot.getChildFile(sanitizeFilename(item.sourceName));
        const auto ext = item.fileExtension.trim().isNotEmpty()
                       ? item.fileExtension.trimCharactersAtStart(".").toLowerCase()
                       : "mp3";
        const auto idPart = sanitizeFilename(item.id).substring(0, 16);
        const auto titlePart = sanitizeFilename(item.title);
        return sourceFolder.getChildFile(titlePart + "_" + idPart + "." + ext);
    }
};

} // namespace taker
