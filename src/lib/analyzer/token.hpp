#ifndef TOKEN_HPP
#define TOKEN_HPP

#include <optional>
#include <string>
#include <format>

enum TokenType { END, IDENT, CHAR, STRING, INTEGER, SYMBOL, KEYWORD, ERROR, NIL };

class Token {
private:
    TokenType type_;
    std::string text_;
    std::string display_text_;
    int row_;
    int col_;


public:
    /** Reset the text and display text values of the current token */
    void reset() {
        type_ = NIL;
        text_ = "";
        display_text_ = "";
        row_ = 0;
        col_ = 0;
    }

    /** Set the text value, and optionally, display value, of the current
     * token
     */
    void set_text(std::string new_text,
             std::optional<std::string> new_display_text = std::nullopt) {
        text_ = new_text;
        display_text_ = new_display_text.value_or(new_text);
    }

    /** 
     * Append to the text value, and optionally, display value, of the current token
     */
    void append_text(std::string new_text,
                std::optional<std::string> new_display_text = std::nullopt) {
        text_ += new_text;
        display_text_.append(new_display_text.value_or(new_text));
    }

    std::string get_text() { return text_; }

    std::string get_display_text() { return display_text_; }
    void set_display_text(std::string dtext) { display_text_ = dtext; }

    int get_row() { return row_; }
    void set_row(int row) { row_ = row; }

    int get_col() { return col_; }
    void set_col(int col) { col_ = col; }

    TokenType get_type() { return type_; }
    void set_type(TokenType t) { type_ = t; }

    std::string to_string(){
        std::string type_string;
        switch (type_) {
        case IDENT:
            type_string = "id ";
            break;
        case CHAR:
            type_string = "character ";
            break;
        case STRING:
            type_string = "string ";
            break;
        case INTEGER:
            type_string = "integer ";
            break;
        case SYMBOL:
            type_string = "";
            break;
        case KEYWORD:
            type_string = "";
            break;
        default:
            type_string = "";
            break;
        }
        return std::format("{}:{} {} {}", get_row(), get_col(), type_string, get_display_text());
    }
};

#endif