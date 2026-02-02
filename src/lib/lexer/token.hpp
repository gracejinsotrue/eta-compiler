#ifndef TOKEN_HPP
#define TOKEN_HPP

#include <optional>
#include <string>

enum TokenType { END, IDENT, CHAR, STRING, INTEGER, SYMBOL, KEYWORD, ERROR };

class TokenValue {
  private:
    std::string text;
    std::string display_text;
    int row_;
    int col_;
    

  public:
    /** Reset the text and display text values of the current token */
    void reset() {
        this->text = "";
        this->display_text = "";
        this->row_ = 0;
        this->col_ = 0;
    }

    /** Set the text value, and optionally, display value, of the current
     * token
     */
    void set(std::string text,
             std::optional<std::string> display_text = std::nullopt) {
        this->text = text;
        this->display_text =
            display_text.has_value() ? display_text.value() : text;
    }

    /** Set the row and column of the current token */
    void set_position(int row, int col) {
        row_ = row;
        col_ = col;
    }

    /** Append to the text value, and optionally, display value, of the current
     * token
     */
    void append(std::string text,
                std::optional<std::string> display_text = std::nullopt) {
        this->text += text;
        if (display_text.has_value()) {
            this->display_text.append(display_text.value());
        } else {
            this->display_text.append(text);
        }
    }

    /** Get the displayable value of the current token */
    std::string get_display() { return display_text; }

    /** Get the raw text value of the current token */
    std::string get_raw() { return text; }

    /** Get the row of the current token */
    int get_row() { return row_; }

    /** Get the column of the current token */
    int get_col() { return col_; }
};


#endif