#pragma once
#include <optional>
#include <string>
enum TokenType { END, IDENT, CHAR, STRING, INTEGER, SYMBOL, KEYWORD, ERROR };

struct TokenValue {
    std::string text;
    std::string display_text;

    void reset() {
        this->text = "";
        this->display_text = "";
    }
    void set(std::string text,
             std::optional<std::string> display_text = std::nullopt) {
        this->text = text;
        this->display_text =
            display_text.has_value() ? display_text.value() : text;
    }
    void append(std::string text,
                std::optional<std::string> display_text = std::nullopt) {
        this->text += text;
        if (display_text.has_value()) {
            this->display_text.append(display_text.value());
        } else {
            this->display_text.append(text);
        }
    }
    std::string get_display() { return display_text; }
};
