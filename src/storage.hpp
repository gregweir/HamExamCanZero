#pragma once

#include "exam.hpp"

#include <filesystem>
#include <optional>
#include <set>

namespace hecz {

struct Settings {
    Language language = Language::english;
    Exam preferred_exam = Exam::basic;
};

class Storage {
public:
    explicit Storage(std::filesystem::path directory);
    const Settings& settings() const { return settings_; }
    const std::optional<Result>& result(Exam exam) const { return results_.at(exam); }
    const std::set<std::string>& bookmarks(Exam exam) const { return bookmarks_.at(exam); }
    const std::string& warning() const { return warning_; }

    void set_language(Language language);
    void set_preferred_exam(Exam exam);
    void toggle_bookmark(Exam exam, const std::string& id);
    void save_result(Exam exam, const Result& result);

private:
    void update_setting(const char* field, const char* value);
    std::filesystem::path directory_;
    Settings settings_;
    std::map<Exam, std::optional<Result>> results_;
    std::map<Exam, std::set<std::string>> bookmarks_;
    std::string warning_;
};

} // namespace hecz
