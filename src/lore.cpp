#include "lore.h"

#include <algorithm>

#include "translation.h"

namespace
{
std::string_view Trim(std::string_view a_text)
{
    const auto first = a_text.find_first_not_of(" \t");
    if (first == std::string_view::npos)
    {
        return {};
    }
    return a_text.substr(first, a_text.find_last_not_of(" \t") - first + 1);
}

std::string ReasonFor(std::string_view a_placeholder)
{
    return std::string{"uses {"} + std::string{a_placeholder} + "}, which this section does not offer";
}
} // namespace

const std::vector<std::string>* DeathOfSkills::Lore::File::Find(std::string_view a_section) const
{
    const auto found = sections.find(a_section);
    return found == sections.end() || found->second.empty() ? nullptr : &found->second;
}

DeathOfSkills::Lore::File DeathOfSkills::Lore::Parse(std::string_view a_bytes)
{
    File file;
    std::vector<std::string>* section{nullptr};

    const auto text = Translation::Decode(a_bytes);
    std::string_view rest{text};
    while (!rest.empty())
    {
        const auto end = rest.find('\n');
        auto line      = rest.substr(0, end);
        rest           = end == std::string_view::npos ? std::string_view{} : rest.substr(end + 1);
        if (line.ends_with('\r'))
        {
            line.remove_suffix(1);
        }

        line = Trim(line);
        if (line.empty() || line.starts_with(';'))
        {
            continue;
        }
        if (line.starts_with('[') && line.ends_with(']'))
        {
            // a section named twice keeps adding to the same pool
            section = &file.sections[std::string{Trim(line.substr(1, line.size() - 2))}];
            continue;
        }
        if (section)
        {
            section->push_back(Translation::Unescape(line));
        }
    }
    return file;
}

void DeathOfSkills::Lore::Overlay(File& a_base, const File& a_over)
{
    for (const auto& [name, lines] : a_over.sections)
    {
        a_base.sections[name] = lines;
    }
}

void DeathOfSkills::Lore::Fallback(File& a_file, const File& a_fallback)
{
    for (const auto& [name, lines] : a_fallback.sections)
    {
        auto& own = a_file.sections[name];
        if (own.empty())
        {
            own = lines;
        }
    }
}

std::vector<DeathOfSkills::Lore::Problem> DeathOfSkills::Lore::Check(
    File& a_file, const std::function<std::optional<Rule>(std::string_view)>& a_rule)
{
    std::vector<Problem> problems;
    for (auto& [name, lines] : a_file.sections)
    {
        const auto rule = a_rule(name);
        if (!rule)
        {
            problems.push_back({name, {}, "is not a section this version knows"});
            continue;
        }

        std::erase_if(lines,
                      [&](const std::string& a_line)
                      {
                          for (const auto placeholder : Translation::Placeholders(a_line))
                          {
                              if (!std::ranges::contains(rule->placeholders, placeholder))
                              {
                                  problems.push_back({name, a_line, ReasonFor(placeholder)});
                                  return true;
                              }
                          }
                          if (Characters(a_line) > rule->maxCharacters)
                          {
                              problems.push_back({name, a_line,
                                                  "is longer than the " + std::to_string(rule->maxCharacters) +
                                                      " characters this section allows"});
                              return true;
                          }
                          return false;
                      });
    }
    return problems;
}

std::size_t DeathOfSkills::Lore::Characters(std::string_view a_text)
{
    return static_cast<std::size_t>(
        std::ranges::count_if(a_text, [](char a_c) { return (static_cast<unsigned char>(a_c) & 0xC0) != 0x80; }));
}
