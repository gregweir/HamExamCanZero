#include "app.hpp"
#include "keyboard.hpp"
#include "src/drivers/sdl/lv_sdl_window.h"

#include <SDL.h>
#include <array>
#include <iostream>
#include <stdexcept>
#include <unistd.h>

using namespace hecz;
namespace fs = std::filesystem;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

lv_obj_t* text(std::string_view part, lv_obj_t* object = lv_screen_active()) {
    if (lv_obj_check_type(object, &lv_label_class) &&
        std::string_view(lv_label_get_text(object)).find(part) != std::string_view::npos) return object;
    for (std::uint32_t i = 0; i < lv_obj_get_child_count(object); ++i) {
        if (auto* found = text(part, lv_obj_get_child(object, static_cast<int>(i)))) return found;
    }
    return nullptr;
}

void capture(const char* directory, const char* name) {
    if (!directory) return;
    auto* image = lv_snapshot_take(lv_screen_active(), LV_COLOR_FORMAT_ARGB8888);
    check(image && image->header.w == 320 && image->header.h == 170, "capture native screen");
    auto* surface = SDL_CreateRGBSurfaceWithFormatFrom(image->data, image->header.w, image->header.h,
                                                      32, image->header.stride, SDL_PIXELFORMAT_ARGB8888);
    check(surface, "create capture surface");
    const auto output = fs::path(directory) / (std::string(name) + ".bmp");
    check(SDL_SaveBMP(surface, output.c_str()) == 0, "save capture");
    SDL_FreeSurface(surface);
    lv_draw_buf_destroy(image);
}

struct TemporaryHome {
    std::string name = (fs::temp_directory_path() / "hecz-preview-XXXXXX").string();
    TemporaryHome() { check(mkdtemp(name.data()), "create preview state directory"); }
    ~TemporaryHome() { fs::remove_all(name); }
};

int main(int argc, char** argv) try {
    TemporaryHome state;
    const auto* images = argc == 2 ? argv[1] : nullptr;
    lv_init();
    lv_tick_set_cb(SDL_GetTicks);
    check(lv_sdl_window_create(320, 170), "open SDL preview");
    {
        Keyboard keyboard;
        App app(state.name, 155);
        const auto press = [&](SDL_Keycode code) {
            SDL_Event event{};
            event.type = SDL_KEYDOWN;
            event.key.keysym.sym = code;
            SDL_PushEvent(&event);
            keyboard.dispatch(app);
            lv_refr_now(nullptr);
        };
        const auto enter = [&] { press(SDLK_RETURN); };
        const auto back = [&] { press(SDLK_ESCAPE); };
        const auto down = [&] { press(SDLK_x); };
        const auto check_answer_help = [&] {
            press(SDLK_h);
            check(text("Answer with keys 1–4 or A–D.") && text("Both are always accepted."),
                  "keyboard help explains both answer inputs");
            back();
        };

        check(text("984 questions") && text("549 questions"), "main shows both bank counts");
        capture(images, "menu");
        press(SDLK_h);
        check(text("Keyboard help") && text("Main menu"), "main keyboard help");
        auto* provider = text("Provided by tartanleaf.com");
        check(provider && lv_obj_get_y(provider) + lv_obj_get_height(provider) <= 30,
              "provider credit fits in the keyboard help header");
        back();
        down();
        down();
        enter();
        check(text("Question language"), "main settings row");
        down();
        enter();
        check(text("Français"), "French is selected");
        back();
        enter();
        enter();
        check(text("B-001") && text("199"), "section counts are visible");
        capture(images, "sections");
        enter();
        enter();
        check(text("découle"), "French accents reach the question view");
        check_answer_help();
        capture(images, "question-fr");
        const auto scroll = [&] { return lv_obj_get_scroll_y(lv_obj_get_parent(text("découle"))); };
        check(scroll() == 0, "start at top of question");
        down();
        check(scroll() == 29, "X scrolls the question by 29 pixels");
        press(SDLK_f);
        check(scroll() == 0, "F scrolls back by 29 pixels");
        press(SDLK_b);
        check(text("Correct") || text("Incorrect"), "B selects the second option in study");
        check(Storage(state.name).bookmarks(Exam::basic).empty(), "answering B leaves bookmarks alone");
        press(SDLK_m);
        check(Storage(state.name).bookmarks(Exam::basic).count("B-001-001-001") == 1, "first bookmark persisted");
        press(SDLK_n);
        check(text("B-001-001-002"), "N advances the study card");
        back();
        back();
        down();
        enter();
        enter();
        check(!Storage(state.name).bookmarks(Exam::basic).empty(), "bookmark survives changing sections");
        press(SDLK_m);
        check(Storage(state.name).bookmarks(Exam::basic).size() == 2, "second section bookmark persisted");
        back();
        back();
        back();
        press(SDLK_x);
        press(SDLK_x);
        enter();
        check(text("Saved questions"), "open the bookmark list");
        enter();
        check(text("découle"), "reopen saved question");
        press(SDLK_m);
        check(Storage(state.name).bookmarks(Exam::basic).size() == 1, "remove a bookmark");
        back();
        back();

        press(SDLK_f);
        enter();
        check(text("1 / 100") && text("0 answered"), "start full Basic exam");
        check_answer_help();
        capture(images, "simulation");
        constexpr std::array<std::pair<SDL_Keycode, char>, 8> answer_keys{{
            {SDLK_1, 'A'}, {SDLK_b, 'B'}, {SDLK_3, 'C'}, {SDLK_d, 'D'},
            {SDLK_a, 'A'}, {SDLK_2, 'B'}, {SDLK_c, 'C'}, {SDLK_4, 'D'}
        }};
        for (const auto& [key, choice] : answer_keys) {
            press(key);
            check(text(std::string("Selected ") + choice), "letter and number keys select the same option");
        }
        check(text("1 answered") && !text("Correct answer"), "exam hides the answer key");
        press(SDLK_n);
        check(text("2 / 100"), "N advances the exam");
        press(SDLK_p);
        check(text("1 / 100") && text("1 answered"), "P returns to the answered question");
        back();
        down();
        enter();
        check(text("Review answered") && text("01."), "review lists answered cards");
        enter();
        check(text("1 / 100"), "review jumps to answered question");
        back();
        down();
        down();
        enter();
        check(text("99 unanswered"), "submit confirmation shows unanswered count");
        down();
        enter();
        check(text("Fail") && text("99 unanswered") && text("Section"), "results count blanks and show sections");
        const auto result = Storage(state.name).result(Exam::basic);
        check(result && result->total == 100 && result->unanswered == 99, "results persisted");
        back();
        back();
        check(text("Last: " + std::to_string(result->percentage()) + "%"), "main shows last result");
        down();
        enter();
        down();
        enter();
        check(text("1 / 50"), "start full Advanced exam");
        back();
        down();
        down();
        down();
        enter();
        check(!Storage(state.name).result(Exam::advanced), "quit leaves last result alone");
        back();
        back();
        check(!app.running(), "Escape exits main");
    }
    {
        const App restarted(state.name, 155);
        const Storage saved(state.name);
        check(saved.settings().language == Language::french &&
              saved.bookmarks(Exam::basic).size() == 1 &&
              saved.result(Exam::basic)->unanswered == 99, "restart preserves progress");
    }
    if (images) {
        TemporaryHome sample_state;
        constexpr unsigned seed = 154;
        std::mt19937 random(seed);
        const auto bank = load_bank(Exam::basic, Language::english);
        const auto paper = make_exam(bank, Exam::basic, random);
        App app(sample_state.name, seed);
        const auto press = [&](Key input) {
            app.key(input);
            lv_refr_now(nullptr);
        };
        press(Key::enter);
        press(Key::down);
        press(Key::enter);
        for (std::size_t i = 0; i < paper.size(); ++i) {
            if (i % 5 != 4) {
                press(static_cast<Key>(static_cast<int>(Key::one) + paper[i].correct(bank)));
            }
            press(Key::next);
        }
        press(Key::enter);
        press(Key::down);
        press(Key::enter);
        check(text("80%") && text("Pass with Honours"), "capture a graded honours paper");
        capture(images, "results");
    }
    lv_deinit();
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
