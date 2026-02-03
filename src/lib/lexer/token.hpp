#ifndef TOKEN_HPP
#define TOKEN_HPP

#include <optional>
#include <string>

enum TokenType { END, IDENT, CHAR, STRING, INTEGER, SYMBOL, KEYWORD, ERROR };

class TokenValue {
private:
    std::string text_;
    std::string display_text_;
    int row_;
    int col_;


public:
    /** Reset the text and display text values of the current token */
    void reset() {
        text_ = "";
        display_text_ = "";
        row_ = 0;
        col_ = 0;
    }

    /** Set the text value, and optionally, display value, of the current
     * token
     */
    void set(std::string new_text,
             std::optional<std::string> new_display_text = std::nullopt) {
        text_ = new_text;
        display_text_ = new_display_text.value_or(new_text);
    }

    /** Set the row and column of the current token */
    void set_position(int row, int col) {
        row_ = row;
        col_ = col;
    }

    /** 
     * Append to the text value, and optionally, display value, of the current token
     */
    void append(std::string new_text,
                std::optional<std::string> new_display_text = std::nullopt) {
        text_ += new_text;
        display_text_.append(new_display_text.value_or(new_text));
    }

    /** Get the displayable value of the current token */
    std::string get_display() { return display_text_; }

    /** Get the raw text value of the current token */
    std::string get_raw() { return text_; }

    /** Get the row of the current token */
    int get_row() { return row_; }

    /** Get the column of the current token */
    int get_col() { return col_; }
};


#endif