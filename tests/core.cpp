#include "exam.hpp"
#include "storage.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <unistd.h>

using namespace hecz;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void verify_exam(Exam exam, const std::map<std::string, int>& expected) {
    Bank bank = load_bank(exam, Language::french);
    std::mt19937 random(155);
    auto sample = make_exam(bank, exam, random);
    const int length = exam_length(exam);
    check(sample.size() == static_cast<std::size_t>(length), "wrong exam length");
    std::set<std::size_t> unique;
    std::map<std::string, int> actual;
    for (const auto& card : sample) {
        unique.insert(card.index);
        ++actual[bank.questions.at(card.index).section];
        const std::set<int> order(card.order.begin(), card.order.end());
        check(order == std::set<int>({0, 1, 2, 3}), "options must form a permutation");
    }
    check(unique.size() == sample.size(), "duplicate sampled question");
    check(actual == expected, "unexpected section weights");
    const auto marks = exam == Exam::basic ? std::array{69, 70, 79, 80} : std::array{68, 70, 78, 80};
    for (const int mark : marks) {
        const int solved = length * mark / 100;
        for (int i = 0; i < length; ++i) {
            sample[i].selected = i < solved ? sample[i].correct(bank) : -1;
        }
        const Result result = grade(bank, exam, sample);
        check(result.correct == solved && result.total == length, "wrong score");
        check(result.unanswered == length - solved, "unanswered questions must be graded incorrect");
        check(result.passed() == (mark >= 70), "incorrect pass boundary");
        check(result.honours(exam) == (exam == Exam::basic && mark >= 80), "incorrect honours boundary");
        int correct = 0;
        for (const auto& [section, row] : result.sections) {
            check(row.total == expected.at(section), "section denominator excludes unanswered");
            correct += row.correct;
        }
        check(correct == solved, "incorrect section numerator");
    }

    for (auto& card : sample) card.selected = (card.correct(bank) + 1) % 4;
    const auto result = grade(bank, exam, sample);
    check(result.correct == 0 && result.unanswered == 0, "wrong answers count as answered");
}

int main() try {
    verify_exam(Exam::basic, {{"B-001",20},{"B-002",10},{"B-003",20},{"B-004",6},
                              {"B-005",15},{"B-006",14},{"B-007",9},{"B-008",6}});
    verify_exam(Exam::advanced, {{"A-001",5},{"A-002",12},{"A-003",6},{"A-004",4},
                                 {"A-005",9},{"A-006",5},{"A-007",9}});
    const auto basic = load_bank(Exam::basic, Language::english);
    const auto french = load_bank(Exam::basic, Language::french);
    check(basic.questions.size() == 984 && french.questions.size() == 984, "incorrect bank size");
    for (std::size_t i = 0; i < basic.questions.size(); ++i) {
        check(basic.questions[i].id == french.questions[i].id, "bilingual ID mismatch");
    }
    check(french.questions.front().text.find("découle") != std::string::npos, "missing UTF-8 accents");

    std::string path = (std::filesystem::temp_directory_path() / "hecz-core-XXXXXX").string();
    check(mkdtemp(path.data()) != nullptr, "could not create fixture directory");
    const auto result = Result{70, 100, 30, {{"B-001", {70, 100}}}};
    {
        Storage state(path);
        check(state.settings().language == Language::english, "initial language must be English");
        Storage other_preview(path);
        state.set_language(Language::french);
        other_preview.set_preferred_exam(Exam::advanced);
        state.toggle_bookmark(Exam::basic, "B-001-001-001");
        state.toggle_bookmark(Exam::advanced, "A-002-003-004");
        state.save_result(Exam::basic, result);
        state.save_result(Exam::advanced, Result{35, 50, 15, {{"A-001", {35, 50}}}});
    }
    {
        Storage reopened(path);
        check(reopened.settings().language == Language::french, "language did not persist");
        check(reopened.settings().preferred_exam == Exam::advanced, "exam default did not persist");
        check(reopened.bookmarks(Exam::basic).count("B-001-001-001") == 1, "Basic bookmark missing");
        check(reopened.bookmarks(Exam::advanced).count("A-002-003-004") == 1, "Advanced bookmark missing");
        reopened.toggle_bookmark(Exam::basic, "B-001-001-001");
        check(reopened.result(Exam::basic)->sections.at("B-001").correct == 70, "section score did not persist");
        check(reopened.result(Exam::advanced)->unanswered == 15, "Advanced score did not persist");
    }
    check(Storage(path).bookmarks(Exam::basic).empty(), "bookmark removal did not persist");
    for (const auto& entry : std::filesystem::directory_iterator(path)) {
        check(entry.path().extension() == ".json", "temporary file left behind");
    }
    std::filesystem::remove_all(path);
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
