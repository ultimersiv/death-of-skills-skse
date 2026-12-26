#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace DeathOfSkills::Lore
{
// a lore file: each [Section] with its lines, in file order
struct File
{
    std::map<std::string, std::vector<std::string>, std::less<>> sections;

    // null when the section is missing or has no lines
    const std::vector<std::string>* Find(std::string_view a_section) const;
};

// UTF-8 with or without a BOM, or UTF-16 LE with one. A line starting with ; is a comment, \n inside a line starts a
// new one, and lines before the first [Section] are ignored
File Parse(std::string_view a_bytes);

// each section a_over has replaces the one of that name in a_base, so a custom file can rewrite a pool
void Overlay(File& a_base, const File& a_over);

// each section a_file lacks, or has empty, comes from a_fallback, so a half-done translation still has every pool
void Fallback(File& a_file, const File& a_fallback);

// what the lines of a section may hold
struct Rule
{
    std::vector<std::string_view> placeholders;
    std::size_t maxCharacters;
};

struct Problem
{
    std::string section;
    std::string line;
    std::string reason;
};

// drops each line using a placeholder its section's rule lacks, or longer than it allows. A section a_rule has no rule
// for is kept, and reported with no line
std::vector<Problem> Check(File& a_file, const std::function<std::optional<Rule>(std::string_view)>& a_rule);

// characters as the player sees them: UTF-8 continuation bytes are not counted
std::size_t Characters(std::string_view a_text);
} // namespace DeathOfSkills::Lore
